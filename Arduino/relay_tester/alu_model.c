#include "alu_model.h"

static const char *const op_names[ALU_OP_COUNT] = { "ARI", "XOR", "OR", "AND", "NOT" };

const char *alu_OpName(uint8_t op)
{
  return (op < ALU_OP_COUNT) ? op_names[op] : "???";
}

void alu_Model(const alu_input_t *in, alu_output_t *out)
{
  out->result_mask = 0xFF;
  out->sign_valid  = 1;
  out->zero_valid  = 1;
  out->carry_valid = 0;
  out->flag_carry  = 0;

  switch (in->op) {

  case ALU_OP_ARITH: {
    uint8_t  carry_read = (in->from_flag_carry ^ in->invert_carry) & 1u;
    uint8_t  b_eff      = in->sign ? (uint8_t)~in->b : in->b;
    uint8_t  cin        = (in->carry_in | carry_read) & 1u;   /* 최종 Carry = OR */
    uint16_t sum        = (uint16_t)in->a + b_eff + cin;
    out->result      = (uint8_t)sum;
    out->flag_carry  = (uint8_t)((sum >> 8) & 1u);            /* 순수 Carry-Out */
    out->carry_valid = 1;
    break;
  }
  case ALU_OP_XOR: out->result = (uint8_t)(in->a ^ in->b); break;
  case ALU_OP_OR:  out->result = (uint8_t)(in->a | in->b); break;
  case ALU_OP_AND: out->result = (uint8_t)(in->a & in->b); break;
  case ALU_OP_NOT:
  default:
    out->result = ALU_NOT_OF_B ? (uint8_t)~in->b : (uint8_t)~in->a;
    break;
  }

  out->flag_sign = (uint8_t)((out->result >> 7) & 1u);
  out->flag_zero = (out->result == 0) ? 1u : 0u;
}
