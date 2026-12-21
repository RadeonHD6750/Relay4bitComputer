#include <Arduino.h>
#include "alu_gpio.h"
#include "alu_pins.h"
#include "test_config.h"
#include "gpio_util.h"
#include "serial_port.h"
#include <string.h>

#define STEP(base, i)  ((uint8_t)((base) + (i) * ALU_PIN_STRIDE))
const uint8_t ALU_PIN_A[8]   = { STEP(ALU_PIN_A_BASE,0),   STEP(ALU_PIN_A_BASE,1),   STEP(ALU_PIN_A_BASE,2),   STEP(ALU_PIN_A_BASE,3),
                                 STEP(ALU_PIN_A_BASE,4),   STEP(ALU_PIN_A_BASE,5),   STEP(ALU_PIN_A_BASE,6),   STEP(ALU_PIN_A_BASE,7) };
const uint8_t ALU_PIN_B[8]   = { STEP(ALU_PIN_B_BASE,0),   STEP(ALU_PIN_B_BASE,1),   STEP(ALU_PIN_B_BASE,2),   STEP(ALU_PIN_B_BASE,3),
                                 STEP(ALU_PIN_B_BASE,4),   STEP(ALU_PIN_B_BASE,5),   STEP(ALU_PIN_B_BASE,6),   STEP(ALU_PIN_B_BASE,7) };
const uint8_t ALU_PIN_RES[8] = { STEP(ALU_PIN_RES_BASE,0), STEP(ALU_PIN_RES_BASE,1), STEP(ALU_PIN_RES_BASE,2), STEP(ALU_PIN_RES_BASE,3),
                                 STEP(ALU_PIN_RES_BASE,4), STEP(ALU_PIN_RES_BASE,5), STEP(ALU_PIN_RES_BASE,6), STEP(ALU_PIN_RES_BASE,7) };

static const uint8_t ctrl_pins[4] = { ALU_PIN_CARRY_IN, ALU_PIN_FROM_FLAG, ALU_PIN_INV_CARRY, ALU_PIN_SIGN };
static const uint8_t op_pins[ALU_OP_COUNT] = { ALU_PIN_OP_ARITH, ALU_PIN_OP_XOR, ALU_PIN_OP_OR,
                                               ALU_PIN_OP_AND, ALU_PIN_OP_NOT };   /* alu_op_t 순서 */
static const uint8_t flag_pins[3] = { ALU_PIN_FLAG_SIGN, ALU_PIN_FLAG_CARRY, ALU_PIN_FLAG_ZERO };

/* 사용 안 하는 핀 목록 (alu_pins.h) */
static const uint8_t unused_list[] = { ALU_UNUSED_PIN_LIST PIN_NONE };
static alu_caps_t caps;

static uint8_t is_unused(uint8_t pin)
{
  for (uint8_t i = 0; unused_list[i] != PIN_NONE; i++)
    if (unused_list[i] == pin) return 1;
  return 0;
}

static uint8_t mask_of(const uint8_t *pins, uint8_t n)
{
  uint8_t m = 0;
  for (uint8_t i = 0; i < n; i++) if (!is_unused(pins[i])) m |= (uint8_t)(1u << i);
  return m;
}

/* 핀별 구동 극성: OP ARITH/XOR/OR/AND 는 OP_ACTIVE_LEVEL, 나머지는 DRV_ACTIVE_LEVEL */
static uint8_t drv_act(uint8_t pin)
{
  for (uint8_t i = 0; i < ALU_OP_COUNT - 1; i++)      /* 마지막(NOT) 제외 */
    if (op_pins[i] == pin) return OP_ACTIVE_LEVEL;
  return DRV_ACTIVE_LEVEL;
}
static uint8_t drv_idle(uint8_t pin) { return (drv_act(pin) == HIGH) ? LOW : HIGH; }

uint8_t alu_gpio_DrvActive(uint8_t pin) { return drv_act(pin); }

/*
 * 구동 방식 (active-LOW 릴레이 모듈 기준)
 *   OFF(유휴) : OUTPUT HIGH   -> 핀을 HIGH 로 강하게 구동, 릴레이 OFF
 *   ON(논리 1): OUTPUT LOW    -> 핀을 LOW 로 내려 릴레이 ON
 * active-HIGH 로 설정된 핀은 반대로 유휴 = OUTPUT LOW, ON = OUTPUT HIGH.
 * 항상 OUTPUT 으로 구동하므로 핀이 떠 있는(플로팅) 구간이 없다.
 * 레벨을 먼저 쓰고 나서 모드를 바꿔 전환 순간의 글리치를 막는다.
 */
static void drive_pin(uint8_t pin, uint8_t on)
{
  digitalWrite(pin, on ? drv_act(pin) : drv_idle(pin));
  pinMode(pin, OUTPUT);
}

/* OUTPUT 전환 시 유휴(릴레이 OFF) 상태로 먼저 둔다 */
static void mode_pin(uint8_t pin, uint8_t mode)
{
  if (is_unused(pin)) return;
  if (mode == OUTPUT) drive_pin(pin, 0);
  else pinMode(pin, mode);
}
/* 신호별 논리 반전 플래그 (기본 전부 0) */
typedef struct { uint8_t a, b, ci, fc, ic, sg, op, res, sign, carry, zero; } alu_inv_t;
static alu_inv_t inv;

static void write_pin(uint8_t pin, uint8_t one, uint8_t invert)
{
  if (!is_unused(pin)) drive_pin(pin, (one ^ invert) & 1u);
}
static void idle_pin(uint8_t pin)                /* 릴레이 OFF (논리 반전과 무관) */
{
  if (!is_unused(pin)) drive_pin(pin, 0);
}
static uint8_t read_pin(uint8_t pin, uint8_t invert)   /* 논리값, 미사용 핀은 0 */
{
  if (is_unused(pin)) return 0;
  return (uint8_t)(((digitalRead(pin) == OUT_ACTIVE_LEVEL) ? 1u : 0u) ^ (invert & 1u));
}

const alu_caps_t *alu_gpio_Caps(void) { return &caps; }
uint8_t alu_gpio_PinUnused(uint8_t pin) { return is_unused(pin); }

void alu_gpio_Init(void)
{
  caps.a_mask    = mask_of(ALU_PIN_A, 8);
  caps.b_mask    = mask_of(ALU_PIN_B, 8);
  caps.res_mask  = mask_of(ALU_PIN_RES, 8);
  caps.ctrl_mask = mask_of(ctrl_pins, 4);
  caps.op_mask   = mask_of(op_pins, ALU_OP_COUNT);
  caps.flag_mask = mask_of(flag_pins, 3);

  for (uint8_t i = 0; i < 8; i++) {
    mode_pin(ALU_PIN_A[i], OUTPUT);
    mode_pin(ALU_PIN_B[i], OUTPUT);
    mode_pin(ALU_PIN_RES[i], OUT_PIN_MODE);
  }
  for (uint8_t i = 0; i < 4; i++) mode_pin(ctrl_pins[i], OUTPUT);
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) mode_pin(op_pins[i], OUTPUT);
  for (uint8_t i = 0; i < 3; i++) mode_pin(flag_pins[i], OUT_PIN_MODE);
  alu_gpio_Safe();
}

void alu_gpio_Drive(const alu_input_t *in)
{
  for (uint8_t i = 0; i < 8; i++) {
    write_pin(ALU_PIN_A[i], (in->a >> i) & 1u, inv.a);
    write_pin(ALU_PIN_B[i], (in->b >> i) & 1u, inv.b);
  }
  write_pin(ALU_PIN_CARRY_IN,  in->carry_in,       inv.ci);
  write_pin(ALU_PIN_FROM_FLAG, in->from_flag_carry, inv.fc);
  write_pin(ALU_PIN_INV_CARRY, in->invert_carry,   inv.ic);
  write_pin(ALU_PIN_SIGN,      in->sign,           inv.sg);
  /* 연산자: one-hot (상호배타) — 선택된 1개만 ON */
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) write_pin(op_pins[i], i == in->op, inv.op);
}

static uint8_t on_of(uint8_t pin, uint8_t one, uint8_t invert)
{
  if (is_unused(pin)) return 0;
  return (uint8_t)((one ^ invert) & 1u);
}

uint8_t alu_gpio_CountOn(const alu_input_t *in)
{
  uint8_t n = 0;
  for (uint8_t i = 0; i < 8; i++) {
    n += on_of(ALU_PIN_A[i], (in->a >> i) & 1u, inv.a);
    n += on_of(ALU_PIN_B[i], (in->b >> i) & 1u, inv.b);
  }
  n += on_of(ALU_PIN_CARRY_IN,  in->carry_in,        inv.ci);
  n += on_of(ALU_PIN_FROM_FLAG, in->from_flag_carry, inv.fc);
  n += on_of(ALU_PIN_INV_CARRY, in->invert_carry,    inv.ic);
  n += on_of(ALU_PIN_SIGN,      in->sign,            inv.sg);
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) n += on_of(op_pins[i], i == in->op, inv.op);
  return n;
}

void alu_gpio_Sample(alu_output_t *out)
{
  out->result = 0;
  for (uint8_t i = 0; i < 8; i++) out->result |= (uint8_t)(read_pin(ALU_PIN_RES[i], inv.res) << i);
  out->flag_sign  = read_pin(ALU_PIN_FLAG_SIGN,  inv.sign);
  out->flag_carry = read_pin(ALU_PIN_FLAG_CARRY, inv.carry);
  out->flag_zero  = read_pin(ALU_PIN_FLAG_ZERO,  inv.zero);
  out->result_mask = caps.res_mask;
  out->sign_valid  = 1;
  out->carry_valid = 1;
  out->zero_valid  = 1;
}

void alu_gpio_Safe(void)
{
  for (uint8_t i = 0; i < 8; i++) { idle_pin(ALU_PIN_A[i]); idle_pin(ALU_PIN_B[i]); }
  for (uint8_t i = 0; i < 4; i++) idle_pin(ctrl_pins[i]);
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) idle_pin(op_pins[i]);
}

/* ---- 신호별 논리 반전 설정 ---- */
typedef struct { const char *name; uint8_t *flag; } inv_entry_t;
#define INV_TABLE_LEN 11
static const inv_entry_t *inv_table(void)
{
  static inv_entry_t t[INV_TABLE_LEN];
  t[0]  = (inv_entry_t){ "a",     &inv.a };     t[1]  = (inv_entry_t){ "b",     &inv.b };
  t[2]  = (inv_entry_t){ "ci",    &inv.ci };    t[3]  = (inv_entry_t){ "fc",    &inv.fc };
  t[4]  = (inv_entry_t){ "ic",    &inv.ic };    t[5]  = (inv_entry_t){ "sg",    &inv.sg };
  t[6]  = (inv_entry_t){ "op",    &inv.op };    t[7]  = (inv_entry_t){ "res",   &inv.res };
  t[8]  = (inv_entry_t){ "sign",  &inv.sign };  t[9]  = (inv_entry_t){ "carry", &inv.carry };
  t[10] = (inv_entry_t){ "zero",  &inv.zero };
  return t;
}

int alu_gpio_SetInvert(const char *name, uint8_t value)
{
  const inv_entry_t *t = inv_table();
  if (strcmp(name, "all") == 0) {                       /* 구동 전체 / 읽기 전체 일괄 */
    for (uint8_t i = 0; i < 7; i++) *t[i].flag = value & 1u;
    return 0;
  }
  if (strcmp(name, "rd") == 0) {
    for (uint8_t i = 7; i < INV_TABLE_LEN; i++) *t[i].flag = value & 1u;
    return 0;
  }
  for (uint8_t i = 0; i < INV_TABLE_LEN; i++)
    if (strcmp(name, t[i].name) == 0) { *t[i].flag = value & 1u; return 0; }
  return -1;
}

void alu_gpio_PrintInvert(void)
{
  const inv_entry_t *t = inv_table();
  sp_Print("ALU logic invert (1 = 반전):");
  for (uint8_t i = 0; i < INV_TABLE_LEN; i++) sp_Printf(" %s=%u", t[i].name, (unsigned)*t[i].flag);
  sp_Print("\r\n");
}
