#include <Arduino.h>
#include "register_gpio.h"
#include "register_pins.h"
#include "gpio_util.h"
#include "test_config.h"

const uint8_t REG_PIN_DATA[8] = {
  REG_PIN_DATA_BASE+0, REG_PIN_DATA_BASE+1, REG_PIN_DATA_BASE+2, REG_PIN_DATA_BASE+3,
  REG_PIN_DATA_BASE+4, REG_PIN_DATA_BASE+5, REG_PIN_DATA_BASE+6, REG_PIN_DATA_BASE+7 };

/* 버스 해제(읽기용): 입력은 항상 INPUT_PULLUP (포토커플러 출력) — 별도 처리 불필요 */
static void release_bus(uint8_t bits)
{
  gpio_ModeBus(REG_PIN_DATA, bits, OUT_PIN_MODE);
}

/* 버스를 유휴 레벨(릴레이 OFF)로 구동: 유휴 레벨을 먼저 써서 글리치 없이 OUTPUT 전환 */
static void drive_idle_bus(uint8_t bits)
{
  gpio_WriteBus(REG_PIN_DATA, bits, 0);
  gpio_ModeBus(REG_PIN_DATA, bits, OUTPUT);
}

void register_gpio_Init(void)
{
  gpio_WritePin(REG_PIN_READ,  0);
  gpio_WritePin(REG_PIN_WRITE, 0);
  pinMode(REG_PIN_READ,  OUTPUT);
  pinMode(REG_PIN_WRITE, OUTPUT);
  register_gpio_Safe(REG_DATA_BITS_MAX);
}

void register_gpio_BeginWrite(uint8_t bits, uint8_t value)
{
  gpio_WriteBus(REG_PIN_DATA, bits, 0);                /* 전환 순간 글리치 방지 */
  gpio_ModeBus(REG_PIN_DATA, bits, OUTPUT);
  gpio_WriteBus(REG_PIN_DATA, bits, value);            /* 데이터 먼저 */
  gpio_WritePin(REG_PIN_WRITE, 1);                     /* 그 다음 Write=1 */
}

void register_gpio_EndWrite(uint8_t bits)
{
  gpio_WritePin(REG_PIN_WRITE, 0);                     /* Write 먼저 내리고 */
  drive_idle_bus(bits);                                /* 유휴 구간: Data 를 유휴 레벨로 유지 */
}

void register_gpio_BeginRead(uint8_t bits)
{
  release_bus(bits);                                   /* 먼저 입력으로 전환(충돌 방지) */
  gpio_WritePin(REG_PIN_READ, 1);                      /* 그 다음 Read=1 */
}

void register_gpio_EndRead(uint8_t bits)
{
  gpio_WritePin(REG_PIN_READ, 0);
  drive_idle_bus(bits);
}

uint8_t register_gpio_Sample(uint8_t bits)
{
  return gpio_ReadBus(REG_PIN_DATA, bits, OUT_ACTIVE_LEVEL);
}

void register_gpio_Safe(uint8_t bits)
{
  gpio_WritePin(REG_PIN_READ,  0);
  gpio_WritePin(REG_PIN_WRITE, 0);
  drive_idle_bus(bits);
}
