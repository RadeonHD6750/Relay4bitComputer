#include <Arduino.h>
#include "alu_gpio.h"
#include "alu_pins.h"
#include "test_config.h"
#include "gpio_util.h"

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

/* OUTPUT 전환 전에 유휴 레벨(릴레이 OFF)을 먼저 써 둔다 -> 전환 순간 릴레이가 ON 되는 글리치 방지 */
static void mode_pin(uint8_t pin, uint8_t mode)
{
  if (is_unused(pin)) return;
  if (mode == OUTPUT) digitalWrite(pin, DRV_IDLE_LEVEL);
  pinMode(pin, mode);
}
static void write_pin(uint8_t pin, uint8_t one)  { if (!is_unused(pin)) gpio_WritePin(pin, one); }
static uint8_t read_pin(uint8_t pin)             /* 논리값, 미사용 핀은 0 */
{
  return (!is_unused(pin) && digitalRead(pin) == OUT_ACTIVE_LEVEL) ? 1u : 0u;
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
    write_pin(ALU_PIN_A[i], (in->a >> i) & 1u);
    write_pin(ALU_PIN_B[i], (in->b >> i) & 1u);
  }
  write_pin(ALU_PIN_CARRY_IN,  in->carry_in);
  write_pin(ALU_PIN_FROM_FLAG, in->from_flag_carry);
  write_pin(ALU_PIN_INV_CARRY, in->invert_carry);
  write_pin(ALU_PIN_SIGN,      in->sign);
  /* 연산자: one-hot (상호배타) — 선택된 1개만 ON */
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) write_pin(op_pins[i], i == in->op);
}

void alu_gpio_Sample(alu_output_t *out)
{
  out->result = 0;
  for (uint8_t i = 0; i < 8; i++) out->result |= (uint8_t)(read_pin(ALU_PIN_RES[i]) << i);
  out->flag_sign  = read_pin(ALU_PIN_FLAG_SIGN);
  out->flag_carry = read_pin(ALU_PIN_FLAG_CARRY);
  out->flag_zero  = read_pin(ALU_PIN_FLAG_ZERO);
  out->result_mask = caps.res_mask;
  out->sign_valid  = 1;
  out->carry_valid = 1;
  out->zero_valid  = 1;
}

void alu_gpio_Safe(void)
{
  for (uint8_t i = 0; i < 8; i++) { write_pin(ALU_PIN_A[i], 0); write_pin(ALU_PIN_B[i], 0); }
  for (uint8_t i = 0; i < 4; i++) write_pin(ctrl_pins[i], 0);
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) write_pin(op_pins[i], 0);
}
