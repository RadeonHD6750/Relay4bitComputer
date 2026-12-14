#ifndef ALU_MODEL_H
#define ALU_MODEL_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 연산자 (하드웨어에서는 각각 1비트, 상호배타 one-hot) */
typedef enum {
  ALU_OP_ARITH = 0,
  ALU_OP_XOR,
  ALU_OP_OR,
  ALU_OP_AND,
  ALU_OP_NOT,
  ALU_OP_COUNT
} alu_op_t;

/* NOT 의 대상 피연산자: 0 = ~A, 1 = ~B  (※ 하드웨어 사양에 맞춰 선택) */
#define ALU_NOT_OF_B   0

typedef struct {
  uint8_t a, b;
  uint8_t op;                /* alu_op_t */
  uint8_t carry_in;          /* Carry 강제 주입 (ARITH 에서만 의미) */
  uint8_t from_flag_carry;   /* Flag Register 에서 읽은 Carry */
  uint8_t invert_carry;      /* 위 값 반전 여부 */
  uint8_t sign;              /* 1 이면 B 를 1의 보수로 */
} alu_input_t;

typedef struct {
  uint8_t result;
  uint8_t flag_sign;         /* result bit7 */
  uint8_t flag_carry;        /* ARITH: 8bit 가산 carry-out */
  uint8_t flag_zero;         /* result == 0 */
  uint8_t result_mask;       /* result 중 비교 대상 비트 (사용 안 하는 핀은 0) */
  uint8_t sign_valid;        /* 0 이면 don't care */
  uint8_t carry_valid;       /* 0 이면 don't care (논리 연산 / 핀 미사용) */
  uint8_t zero_valid;        /* 0 이면 don't care */
} alu_output_t;

/* 하드웨어와 무관한 기대값 계산 (순수 함수) */
void        alu_Model(const alu_input_t *in, alu_output_t *out);
const char *alu_OpName(uint8_t op);

#ifdef __cplusplus
}
#endif
#endif
