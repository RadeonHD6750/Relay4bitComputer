#include <stdio.h>
#include <string.h>
#include "alu_report.h"
#include "alu_pins.h"
#include "serial_port.h"

static void print_unused(const alu_caps_t *c);

void alu_report_Pins(void)
{
  sp_Print("ALU pin map (Arduino Mega 2560)\r\n");
  sp_Printf("  A[7:0]      : D%d,%d,...,%d (bit0..bit7, step %d)  OUT\r\n",
            ALU_PIN_A_BASE, ALU_PIN_A_BASE + ALU_PIN_STRIDE, ALU_PIN_A_BASE + 7 * ALU_PIN_STRIDE, ALU_PIN_STRIDE);
  sp_Printf("  B[7:0]      : D%d,%d,...,%d (bit0..bit7, step %d)  OUT\r\n",
            ALU_PIN_B_BASE, ALU_PIN_B_BASE + ALU_PIN_STRIDE, ALU_PIN_B_BASE + 7 * ALU_PIN_STRIDE, ALU_PIN_STRIDE);
  sp_Printf("  Carry-in    : D%d  OUT\r\n", ALU_PIN_CARRY_IN);
  sp_Printf("  FromFlagCy  : D%d  OUT\r\n", ALU_PIN_FROM_FLAG);
  sp_Printf("  InvertCarry : D%d  OUT\r\n", ALU_PIN_INV_CARRY);
  sp_Printf("  Sign        : D%d  OUT\r\n", ALU_PIN_SIGN);
  sp_Printf("  OP ARITH    : D%d  OUT  (OP 5개는 one-hot, 상호배타)\r\n", ALU_PIN_OP_ARITH);
  sp_Printf("  OP XOR      : D%d  OUT\r\n", ALU_PIN_OP_XOR);
  sp_Printf("  OP OR       : D%d  OUT\r\n", ALU_PIN_OP_OR);
  sp_Printf("  OP AND      : D%d  OUT\r\n", ALU_PIN_OP_AND);
  sp_Printf("  OP NOT      : D%d  OUT\r\n", ALU_PIN_OP_NOT);
  sp_Printf("  RESULT[7:0] : D%d,%d,...,%d (bit0..bit7, step %d)  IN\r\n",
            ALU_PIN_RES_BASE, ALU_PIN_RES_BASE + ALU_PIN_STRIDE, ALU_PIN_RES_BASE + 7 * ALU_PIN_STRIDE, ALU_PIN_STRIDE);
  sp_Printf("  Flag Sign   : D%d  IN\r\n", ALU_PIN_FLAG_SIGN);
  sp_Printf("  Flag Carry  : D%d  IN\r\n", ALU_PIN_FLAG_CARRY);
  sp_Printf("  Flag Zero   : D%d  IN\r\n", ALU_PIN_FLAG_ZERO);
  print_unused(alu_gpio_Caps());
}

static void print_unused(const alu_caps_t *c)
{
  char buf[96]; buf[0] = '\0';
  size_t n = 0;
  #define ADD(txt) do { n += (size_t)snprintf(buf + n, sizeof(buf) - n, "%s%s", n ? ", " : "", (txt)); \
                        if (n >= sizeof(buf)) n = sizeof(buf) - 1; } while (0)
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++)
    if (!((c->op_mask >> i) & 1u)) { char t[12]; snprintf(t, sizeof(t), "OP_%s", alu_OpName(i)); ADD(t); }
  if (!(c->flag_mask & 1u)) ADD("FLAG_SIGN");
  if (!(c->flag_mask & 2u)) ADD("FLAG_CARRY");
  if (!(c->flag_mask & 4u)) ADD("FLAG_ZERO");
  if ((c->ctrl_mask & 1u) == 0) ADD("CARRY_IN");
  if ((c->ctrl_mask & 2u) == 0) ADD("FROM_FLAG");
  if ((c->ctrl_mask & 4u) == 0) ADD("INV_CARRY");
  if ((c->ctrl_mask & 8u) == 0) ADD("SIGN");
  if (c->a_mask   != 0xFF) { char t[16]; snprintf(t, sizeof(t), "A(use 0x%02X)", (unsigned)c->a_mask);   ADD(t); }
  if (c->b_mask   != 0xFF) { char t[16]; snprintf(t, sizeof(t), "B(use 0x%02X)", (unsigned)c->b_mask);   ADD(t); }
  if (c->res_mask != 0xFF) { char t[18]; snprintf(t, sizeof(t), "RES(use 0x%02X)", (unsigned)c->res_mask); ADD(t); }
  #undef ADD
  if (n) sp_Printf("  unused: %s\r\n", buf);
}

void alu_report_Begin(uint8_t bits, uint16_t count, uint16_t settle_ms, int8_t op_filter,
                      const alu_caps_t *caps)
{
  sp_Printf("\r\n:alu %u %u  (settle=%ums, hw=8bit, op=%s)\r\n",
            (unsigned)bits, (unsigned)count, (unsigned)settle_ms,
            op_filter < 0 ? "ALL" : alu_OpName((uint8_t)op_filter));
  print_unused(caps);
  sp_Print(" #    | OP  | A    B    CI FC IC SG | EXP  S C Z | ACT  S C Z | RES\r\n");
  sp_Print("------+-----+-----------------------+------------+------------+-----------\r\n");
}

void alu_report_BeginVec(const char *title, uint16_t settle_ms, const alu_caps_t *caps)
{
  sp_Printf("\r\n:alu %s  (settle=%ums, hw=8bit)\r\n", title, (unsigned)settle_ms);
  print_unused(caps);
  sp_Print(" #    | OP  | A    B    CI FC IC SG | EXP  S C Z | ACT  S C Z | RES\r\n");
  sp_Print("------+-----+-----------------------+------------+------------+-----------\r\n");
}

static char flag_ch(uint8_t valid, uint8_t v) { return valid ? (char)('0' + (v & 1u)) : '-'; }

uint8_t alu_report_Row(uint16_t idx, const alu_input_t *in,
                       const alu_output_t *exp, const alu_output_t *act,
                       const alu_caps_t *caps)
{
  char why[40];
  why[0] = '\0';

  uint8_t rdiff = (uint8_t)((exp->result ^ act->result) & exp->result_mask);
  if (rdiff) {
    char t[16];
    snprintf(t, sizeof(t), "RES(x%02X) ", (unsigned)rdiff);
    strncat(why, t, sizeof(why) - strlen(why) - 1);
  }
  if (exp->sign_valid  && exp->flag_sign  != act->flag_sign)  strncat(why, "SIGN ",  sizeof(why) - strlen(why) - 1);
  if (exp->carry_valid && exp->flag_carry != act->flag_carry) strncat(why, "CARRY ", sizeof(why) - strlen(why) - 1);
  if (exp->zero_valid  && exp->flag_zero  != act->flag_zero)  strncat(why, "ZERO ",  sizeof(why) - strlen(why) - 1);

  uint8_t pass = (why[0] == '\0');

  /* EXP: 비교 안 하는 항목은 '-'.  ACT: 핀을 안 쓰는 Flag 는 '-' */
  sp_Printf("%-5u | %-3s | 0x%02X 0x%02X  %u  %u  %u  %u | 0x%02X %c %c %c | 0x%02X %c %c %c | %s%s\r\n",
            (unsigned)idx, alu_OpName(in->op),
            (unsigned)in->a, (unsigned)in->b,
            (unsigned)in->carry_in, (unsigned)in->from_flag_carry,
            (unsigned)in->invert_carry, (unsigned)in->sign,
            (unsigned)(exp->result & exp->result_mask),
            flag_ch(exp->sign_valid, exp->flag_sign), flag_ch(exp->carry_valid, exp->flag_carry), flag_ch(exp->zero_valid, exp->flag_zero),
            (unsigned)(act->result & exp->result_mask),
            flag_ch(caps->flag_mask & 1u, act->flag_sign), flag_ch((caps->flag_mask >> 1) & 1u, act->flag_carry),
            flag_ch((caps->flag_mask >> 2) & 1u, act->flag_zero),
            pass ? "PASS" : "FAIL ", why);
  return pass;
}

void alu_report_Summary(uint16_t total, uint16_t pass, uint16_t fail, uint8_t aborted)
{
  sp_Printf("SUMMARY: %u tests, %u PASS, %u FAIL%s\r\n",
            (unsigned)total, (unsigned)pass, (unsigned)fail,
            aborted ? "  (ABORTED)" : "");
}
