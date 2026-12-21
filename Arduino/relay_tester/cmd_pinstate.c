#include <Arduino.h>
#include <stdint.h>
#include "cmd_pinstate.h"
#include "alu_pins.h"
#include "alu_gpio.h"
#include "register_pins.h"
#include "register_gpio.h"
#include "serial_port.h"
#include "test_config.h"

static const uint8_t p_ci[1]  = { ALU_PIN_CARRY_IN };
static const uint8_t p_fc[1]  = { ALU_PIN_FROM_FLAG };
static const uint8_t p_ic[1]  = { ALU_PIN_INV_CARRY };
static const uint8_t p_sg[1]  = { ALU_PIN_SIGN };
static const uint8_t p_op[5]  = { ALU_PIN_OP_ARITH, ALU_PIN_OP_XOR, ALU_PIN_OP_OR, ALU_PIN_OP_AND, ALU_PIN_OP_NOT };
static const uint8_t p_fl[3]  = { ALU_PIN_FLAG_SIGN, ALU_PIN_FLAG_CARRY, ALU_PIN_FLAG_ZERO };
static const uint8_t p_rd[1]  = { REG_PIN_READ };
static const uint8_t p_wr[1]  = { REG_PIN_WRITE };

static uint8_t high_out[40];
static uint8_t high_cnt;

/* 한 그룹의 레벨을 MSB 먼저 출력. 출력 핀: 논리값(1=릴레이 ON). 입력 핀: 논리값(OUT_ACTIVE_LEVEL 기준) */
static void show(const char *name, const uint8_t *pins, uint8_t n, uint8_t is_out)
{
  char bits[9];
  for (uint8_t i = 0; i < n; i++) {
    uint8_t pin = pins[n - 1 - i];
    char c;
    if (alu_gpio_PinUnused(pin)) {
      c = 'x';
    } else if (is_out) {
      uint8_t on = (digitalRead(pin) == alu_gpio_DrvActive(pin));   /* 논리 1 = 릴레이 ON (핀별 극성) */
      c = on ? '1' : '0';
      if (on && high_cnt < sizeof(high_out)) high_out[high_cnt++] = pin;
    } else {
      c = (digitalRead(pin) == OUT_ACTIVE_LEVEL) ? '1' : '0';
    }
    bits[i] = c;
  }
  bits[n] = '\0';
  sp_Printf("  %-14s %s  %s\r\n", name, bits, is_out ? "OUT (1=릴레이 ON)" : "IN  (1=논리 1)");
}

int cmd_pinstate_Handler(int argc, char **argv)
{
  (void)argc; (void)argv;
  high_cnt = 0;

  sp_Printf("Pin state (MSB first, x = unused)  drive polarity: relay ON = pin %s\r\n",
            DRV_ACTIVE_LEVEL == HIGH ? "HIGH" : "LOW");
  show("A[7:0]",        ALU_PIN_A,   8, 1);
  show("B[7:0]",        ALU_PIN_B,   8, 1);
  show("CarryIn",       p_ci, 1, 1);
  show("FromFlagCarry", p_fc, 1, 1);
  show("InvertCarry",   p_ic, 1, 1);
  show("Sign",          p_sg, 1, 1);
  show("OP[NOT..ARI]",  p_op, 5, 1);
  show("REG Data",      REG_PIN_DATA, REG_DATA_BITS_MAX, 1);   /* 유휴 시 릴레이 OFF 레벨로 구동 중이어야 함 */
  show("REG Read",      p_rd, 1, 1);
  show("REG Write",     p_wr, 1, 1);
  show("RESULT[7:0]",   ALU_PIN_RES, 8, 0);
  show("Flag[Z,C,S]",   p_fl, 3, 0);

  if (high_cnt == 0) {
    sp_Print("ON(active) outputs: none\r\n");
  } else {
    sp_Print("ON(active) outputs: ");
    for (uint8_t i = 0; i < high_cnt; i++) sp_Printf("D%u ", (unsigned)high_out[i]);
    sp_Print("\r\n");
  }
  return 0;
}
