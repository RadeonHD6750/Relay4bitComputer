#include <stdio.h>
#include <string.h>
#include "alu_report.h"
#include "alu_pins.h"
#include "serial_port.h"

void alu_report_Pins(void)
{
  sp_Print("ALU pin map (Arduino Mega 2560)\r\n");
  sp_Printf("  A[7:0]      : D%d..D%d (bit0..bit7)  OUT\r\n", ALU_PIN_A_BASE, ALU_PIN_A_BASE + 7);
  sp_Printf("  B[7:0]      : D%d..D%d (bit0..bit7)  OUT\r\n", ALU_PIN_B_BASE, ALU_PIN_B_BASE + 7);
  sp_Printf("  Carry-in    : D%d  OUT\r\n", ALU_PIN_CARRY_IN);
  sp_Printf("  FromFlagCy  : D%d  OUT\r\n", ALU_PIN_FROM_FLAG);
  sp_Printf("  InvertCarry : D%d  OUT\r\n", ALU_PIN_INV_CARRY);
  sp_Printf("  Sign        : D%d  OUT\r\n", ALU_PIN_SIGN);
  sp_Printf("  OP ARITH    : D%d  OUT  (OP 5개는 one-hot, 상호배타)\r\n", ALU_PIN_OP_ARITH);
  sp_Printf("  OP XOR      : D%d  OUT\r\n", ALU_PIN_OP_XOR);
  sp_Printf("  OP OR       : D%d  OUT\r\n", ALU_PIN_OP_OR);
  sp_Printf("  OP AND      : D%d  OUT\r\n", ALU_PIN_OP_AND);
  sp_Printf("  OP NOT      : D%d  OUT\r\n", ALU_PIN_OP_NOT);
  sp_Printf("  RESULT[7:0] : D%d..D%d (bit0..bit7)  IN\r\n", ALU_PIN_RES_BASE, ALU_PIN_RES_BASE + 7);
  sp_Printf("  Flag Sign   : D%d  IN\r\n", ALU_PIN_FLAG_SIGN);
  sp_Printf("  Flag Carry  : D%d  IN\r\n", ALU_PIN_FLAG_CARRY);
  sp_Printf("  Flag Zero   : D%d  IN\r\n", ALU_PIN_FLAG_ZERO);
}

void alu_report_Begin(uint8_t bits, uint16_t count, uint16_t settle_ms, int8_t op_filter)
{
  sp_Printf("\r\n:alu %u %u  (settle=%ums, hw=8bit, op=%s)\r\n",
            (unsigned)bits, (unsigned)count, (unsigned)settle_ms,
            op_filter < 0 ? "ALL" : alu_OpName((uint8_t)op_filter));
  sp_Print(" #    | OP  | A    B    CI FC IC SG | EXP  S C Z | ACT  S C Z | RES\r\n");
  sp_Print("------+-----+-----------------------+------------+------------+-----------\r\n");
}

uint8_t alu_report_Row(uint16_t idx, const alu_input_t *in,
                       const alu_output_t *exp, const alu_output_t *act)
{
  char why[40];
  why[0] = '\0';

  if (exp->result != act->result) {
    char t[16];
    snprintf(t, sizeof(t), "RES(x%02X) ", (unsigned)(exp->result ^ act->result));
    strncat(why, t, sizeof(why) - strlen(why) - 1);
  }
  if (exp->flag_sign  != act->flag_sign)  strncat(why, "SIGN ",  sizeof(why) - strlen(why) - 1);
  if (exp->carry_valid && exp->flag_carry != act->flag_carry) strncat(why, "CARRY ", sizeof(why) - strlen(why) - 1);
  if (exp->flag_zero  != act->flag_zero)  strncat(why, "ZERO ",  sizeof(why) - strlen(why) - 1);

  uint8_t pass = (why[0] == '\0');

  char exp_c = exp->carry_valid ? (char)('0' + exp->flag_carry) : '-';   /* 논리 연산은 Carry 비교 안 함 */

  sp_Printf("%-5u | %-3s | 0x%02X 0x%02X  %u  %u  %u  %u | 0x%02X %u %c %u | 0x%02X %u %u %u | %s%s\r\n",
            (unsigned)idx, alu_OpName(in->op),
            (unsigned)in->a, (unsigned)in->b,
            (unsigned)in->carry_in, (unsigned)in->from_flag_carry,
            (unsigned)in->invert_carry, (unsigned)in->sign,
            (unsigned)exp->result, (unsigned)exp->flag_sign, exp_c, (unsigned)exp->flag_zero,
            (unsigned)act->result, (unsigned)act->flag_sign, (unsigned)act->flag_carry, (unsigned)act->flag_zero,
            pass ? "PASS" : "FAIL ", why);
  return pass;
}

void alu_report_Summary(uint16_t total, uint16_t pass, uint16_t fail, uint8_t aborted)
{
  sp_Printf("SUMMARY: %u tests, %u PASS, %u FAIL%s\r\n",
            (unsigned)total, (unsigned)pass, (unsigned)fail,
            aborted ? "  (ABORTED)" : "");
}
