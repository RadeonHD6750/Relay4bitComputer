#include "alu_model.h"

void alu_Model(const alu_input_t *in, alu_output_t *out)
{
  uint8_t  carry_read = (in->from_flag_carry ^ in->invert_carry) & 1u;
  uint8_t  b_eff      = in->sign ? (uint8_t)~in->b : in->b;
  uint8_t  cin        = (in->carry_in | carry_read) & 1u;   /* 최종 Carry = OR */
  uint16_t sum        = (uint16_t)in->a + b_eff + cin;

  out->result     = (uint8_t)sum;
  out->flag_carry = (uint8_t)((sum >> 8) & 1u);             /* 순수 Carry-Out */
  out->flag_sign  = (uint8_t)((out->result >> 7) & 1u);
  out->flag_zero  = (out->result == 0) ? 1u : 0u;
}
