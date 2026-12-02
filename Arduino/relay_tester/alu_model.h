#ifndef ALU_MODEL_H
#define ALU_MODEL_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint8_t a, b;
  uint8_t carry_in;          /* Carry 강제 주입 */
  uint8_t from_flag_carry;   /* Flag Register 에서 읽은 Carry */
  uint8_t invert_carry;      /* 위 값 반전 여부 */
  uint8_t sign;              /* 1 이면 B 를 1의 보수로 */
} alu_input_t;

typedef struct {
  uint8_t result;
  uint8_t flag_sign;         /* result bit7 */
  uint8_t flag_carry;        /* 8bit 가산 carry-out */
  uint8_t flag_zero;         /* result == 0 */
} alu_output_t;

/* 하드웨어와 무관한 기대값 계산 (순수 함수) */
void alu_Model(const alu_input_t *in, alu_output_t *out);

#ifdef __cplusplus
}
#endif
#endif
