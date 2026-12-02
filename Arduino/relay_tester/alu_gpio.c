#include <Arduino.h>
#include "alu_gpio.h"
#include "alu_pins.h"
#include "gpio_util.h"
#include "test_config.h"

const uint8_t ALU_PIN_A[8]   = { ALU_PIN_A_BASE+0, ALU_PIN_A_BASE+1, ALU_PIN_A_BASE+2, ALU_PIN_A_BASE+3,
                                 ALU_PIN_A_BASE+4, ALU_PIN_A_BASE+5, ALU_PIN_A_BASE+6, ALU_PIN_A_BASE+7 };
const uint8_t ALU_PIN_B[8]   = { ALU_PIN_B_BASE+0, ALU_PIN_B_BASE+1, ALU_PIN_B_BASE+2, ALU_PIN_B_BASE+3,
                                 ALU_PIN_B_BASE+4, ALU_PIN_B_BASE+5, ALU_PIN_B_BASE+6, ALU_PIN_B_BASE+7 };
const uint8_t ALU_PIN_RES[8] = { ALU_PIN_RES_BASE+0, ALU_PIN_RES_BASE+1, ALU_PIN_RES_BASE+2, ALU_PIN_RES_BASE+3,
                                 ALU_PIN_RES_BASE+4, ALU_PIN_RES_BASE+5, ALU_PIN_RES_BASE+6, ALU_PIN_RES_BASE+7 };

static const uint8_t ctrl_pins[4] = { ALU_PIN_CARRY_IN, ALU_PIN_FROM_FLAG, ALU_PIN_INV_CARRY, ALU_PIN_SIGN };
static const uint8_t op_pins[ALU_OP_COUNT] = { ALU_PIN_OP_ARITH, ALU_PIN_OP_XOR, ALU_PIN_OP_OR,
                                               ALU_PIN_OP_AND, ALU_PIN_OP_NOT };   /* alu_op_t 순서 */
static const uint8_t flag_pins[3] = { ALU_PIN_FLAG_SIGN, ALU_PIN_FLAG_CARRY, ALU_PIN_FLAG_ZERO };

void alu_gpio_Init(void)
{
  gpio_ModeBus(ALU_PIN_A, 8, OUTPUT);
  gpio_ModeBus(ALU_PIN_B, 8, OUTPUT);
  gpio_ModeBus(ctrl_pins, 4, OUTPUT);
  gpio_ModeBus(op_pins, ALU_OP_COUNT, OUTPUT);
  gpio_ModeBus(ALU_PIN_RES, 8, OUT_PIN_MODE);
  gpio_ModeBus(flag_pins, 3, OUT_PIN_MODE);
  alu_gpio_Safe();
}

void alu_gpio_Drive(const alu_input_t *in)
{
  gpio_WriteBus(ALU_PIN_A, 8, in->a);
  gpio_WriteBus(ALU_PIN_B, 8, in->b);
  digitalWrite(ALU_PIN_CARRY_IN,  in->carry_in       ? HIGH : LOW);
  digitalWrite(ALU_PIN_FROM_FLAG, in->from_flag_carry ? HIGH : LOW);
  digitalWrite(ALU_PIN_INV_CARRY, in->invert_carry   ? HIGH : LOW);
  digitalWrite(ALU_PIN_SIGN,      in->sign           ? HIGH : LOW);
  /* 연산자: one-hot (상호배타) — 선택된 1개만 HIGH */
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++)
    digitalWrite(op_pins[i], (i == in->op) ? HIGH : LOW);
}

void alu_gpio_Sample(alu_output_t *out)
{
  out->result     = gpio_ReadBus(ALU_PIN_RES, 8, OUT_ACTIVE_LEVEL);
  out->flag_sign  = (digitalRead(ALU_PIN_FLAG_SIGN)  == OUT_ACTIVE_LEVEL) ? 1u : 0u;
  out->flag_carry = (digitalRead(ALU_PIN_FLAG_CARRY) == OUT_ACTIVE_LEVEL) ? 1u : 0u;
  out->flag_zero  = (digitalRead(ALU_PIN_FLAG_ZERO)  == OUT_ACTIVE_LEVEL) ? 1u : 0u;
  out->carry_valid = 1;
}

void alu_gpio_Safe(void)
{
  gpio_WriteBus(ALU_PIN_A, 8, 0);
  gpio_WriteBus(ALU_PIN_B, 8, 0);
  gpio_WriteBus(ctrl_pins, 4, 0);
  gpio_WriteBus(op_pins, ALU_OP_COUNT, 0);
}
