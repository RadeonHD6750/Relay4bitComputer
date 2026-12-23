#include <stdio.h>
#include <Arduino.h>
#include "mem_task.h"
#include "mem_pins.h"
#include "mem_store.h"
#include "serial_port.h"

static const uint8_t PA_PINS[8]  = MEM_PA_PINS;
static const uint8_t PD_PINS[16] = MEM_PD_PINS;
static const uint8_t DA_PINS[8]  = MEM_DA_PINS;
static const uint8_t DD_PINS[8]  = MEM_DD_PINS;

static uint8_t  active;
static uint16_t settle_ms;
static uint8_t  pending;
static uint32_t t_change;
static uint32_t last_key;

/* 입력 핀을 하위 비트부터 읽어 값으로 만든다 */
static uint16_t read_bus(const uint8_t *pins, uint8_t n)
{
  uint16_t v = 0;
  for (uint8_t i = 0; i < n; i++) {
    if (digitalRead(pins[i]) == HIGH) v |= (uint16_t)(1u << i);
  }
  return v;
}

/* 출력 구동: 레벨을 먼저 쓰고 OUTPUT 으로 전환 (글리치 방지) */
static void drive_bus(const uint8_t *pins, uint8_t n, uint16_t value)
{
  for (uint8_t i = 0; i < n; i++) {
    digitalWrite(pins[i], ((value >> i) & 1u) ? HIGH : LOW);
    pinMode(pins[i], OUTPUT);
  }
}

static void release_bus(const uint8_t *pins, uint8_t n)
{
  for (uint8_t i = 0; i < n; i++) pinMode(pins[i], INPUT);
}

static uint8_t ctrl_on(uint8_t pin)
{
  return (digitalRead(pin) == MEM_CTRL_ACTIVE_LEVEL) ? 1u : 0u;
}

static uint32_t snapshot_key(void)
{
  uint32_t pa = read_bus(PA_PINS, 8);
  uint32_t da = read_bus(DA_PINS, 8);
  uint32_t ctrl = ctrl_on(MEM_PIN_PROG_READ)
                | (ctrl_on(MEM_PIN_PROG_EN) << 1)
                | (ctrl_on(MEM_PIN_DATA_READ) << 2)
                | (ctrl_on(MEM_PIN_DATA_WRITE) << 3)
                | (ctrl_on(MEM_PIN_DATA_EN) << 4);
  return pa | (da << 8) | (ctrl << 16);
}

/* settle 이후 한 번 판정: 하버드 구조 — 프로그램/데이터 동시 접근 */
static void respond(void)
{
  uint8_t pa = (uint8_t)read_bus(PA_PINS, 8);
  uint8_t da = (uint8_t)read_bus(DA_PINS, 8);
  uint8_t pr = ctrl_on(MEM_PIN_PROG_READ);
  uint8_t pe = ctrl_on(MEM_PIN_PROG_EN);
  uint8_t dr = ctrl_on(MEM_PIN_DATA_READ);
  uint8_t dw = ctrl_on(MEM_PIN_DATA_WRITE);
  uint8_t de = ctrl_on(MEM_PIN_DATA_EN);

  char pb[24], db[24];

  /* 프로그램: 읽기 전용. EN && READ 일 때만 구동, 그 밖에는 해제 */
  if (pe && pr) {
    drive_bus(PD_PINS, 16, mem_prog[pa]);
    snprintf(pb, sizeof(pb), "P 0x%02X R 0x%04X", pa, mem_prog[pa]);
  } else {
    release_bus(PD_PINS, 16);
    snprintf(pb, sizeof(pb), "P 0x%02X -      ", pa);
  }

  /* 데이터: EN && READ 면 구동, EN && WRITE 면 읽어서 저장, 그 밖에는 해제 */
  if (de && dr) {
    drive_bus(DD_PINS, 8, mem_data[da]);
    snprintf(db, sizeof(db), "D 0x%02X R 0x%02X", da, mem_data[da]);
  } else if (de && dw) {
    mem_data[da] = (uint8_t)read_bus(DD_PINS, 8);
    release_bus(DD_PINS, 8);
    snprintf(db, sizeof(db), "D 0x%02X W 0x%02X", da, mem_data[da]);
  } else {
    release_bus(DD_PINS, 8);
    snprintf(db, sizeof(db), "D 0x%02X -      ", da);
  }

  /* 접근이 있었을 때만 출력 (주소만 바뀐 경우 조용히 응답) */
  if (pe || de) {
    sp_Printf("%s | %s\r\n", pb, db);
  }
}

void mem_Init(void)
{
  active = 0;
  pending = 0;
  mem_store_Zero();
}

void mem_Start(uint16_t settle)
{
  release_bus(PA_PINS, 8);
  release_bus(PD_PINS, 16);
  release_bus(DA_PINS, 8);
  release_bus(DD_PINS, 8);
  pinMode(MEM_PIN_PROG_READ, INPUT);
  pinMode(MEM_PIN_PROG_EN, INPUT);
  pinMode(MEM_PIN_DATA_READ, INPUT);
  pinMode(MEM_PIN_DATA_WRITE, INPUT);
  pinMode(MEM_PIN_DATA_EN, INPUT);

  settle_ms = settle;
  pending = 0;
  last_key = 0xFFFFFFFFUL;   /* 첫 루프에서 현재 상태를 한 번 판정 */
  active = 1;
}

void mem_Stop(void)
{
  release_bus(PA_PINS, 8);
  release_bus(PD_PINS, 16);
  release_bus(DA_PINS, 8);
  release_bus(DD_PINS, 8);
  pinMode(MEM_PIN_PROG_READ, INPUT);
  pinMode(MEM_PIN_PROG_EN, INPUT);
  pinMode(MEM_PIN_DATA_READ, INPUT);
  pinMode(MEM_PIN_DATA_WRITE, INPUT);
  pinMode(MEM_PIN_DATA_EN, INPUT);
  active = 0;
  pending = 0;
}

uint8_t mem_IsActive(void)
{
  return active;
}

void mem_Task(void)
{
  if (!active) return;

  uint32_t key = snapshot_key();
  if (key != last_key) {
    last_key = key;
    pending = 1;
    t_change = millis();
  }
  if (pending && (uint32_t)(millis() - t_change) >= settle_ms) {
    pending = 0;
    respond();
  }
}
