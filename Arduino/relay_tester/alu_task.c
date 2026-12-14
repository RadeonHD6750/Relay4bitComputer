#include <Arduino.h>
#include "alu_task.h"
#include "alu_model.h"
#include "alu_gpio.h"
#include "alu_report.h"
#include "rng_util.h"

typedef enum {
  ALU_IDLE = 0,
  ALU_PREPARE,
  ALU_SETTLE,
  ALU_EVALUATE,
  ALU_FINISH
} alu_state_t;

static alu_state_t  state = ALU_IDLE;
static uint8_t      bits;
static uint16_t     count, done, pass_cnt, fail_cnt, settle_ms;
static uint8_t      aborted;
static int8_t       op_sel;
static uint32_t     t_start;
static alu_input_t  cur_in;
static alu_output_t cur_exp;

void alu_Init(void)
{
  alu_gpio_Init();
  rng_Init();
  state = ALU_IDLE;
}

uint8_t alu_OpUsable(uint8_t op)
{
  return (op < ALU_OP_COUNT) && ((alu_gpio_Caps()->op_mask >> op) & 1u);
}

/* 사용 가능한 연산자 중 랜덤 선택 (없으면 255) */
static uint8_t pick_op(void)
{
  uint8_t usable = 0;
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++) usable += alu_OpUsable(i);
  if (usable == 0) return 255;
  uint8_t k = rng_Range(usable);
  for (uint8_t i = 0; i < ALU_OP_COUNT; i++)
    if (alu_OpUsable(i) && k-- == 0) return i;
  return 255;
}

int alu_Request(uint8_t b, uint16_t c, uint16_t s, int8_t op_filter)
{
  if (state != ALU_IDLE) return -1;
  if (op_filter >= 0 && !alu_OpUsable((uint8_t)op_filter)) return -2;
  if (op_filter < 0 && alu_gpio_Caps()->op_mask == 0) return -3;

  bits = b; count = c; settle_ms = s; op_sel = op_filter;
  done = pass_cnt = fail_cnt = 0;
  aborted = 0;
  alu_report_Begin(bits, count, settle_ms, op_sel, alu_gpio_Caps());
  state = ALU_PREPARE;
  return 0;
}

void alu_Abort(void)
{
  if (state == ALU_IDLE) return;
  aborted = 1;
  state = ALU_FINISH;
  alu_Task();                 /* 즉시 종료 처리(요약 출력, 핀 안전 상태) */
}

uint8_t alu_IsBusy(void) { return state != ALU_IDLE; }

void alu_Task(void)
{
  const alu_caps_t *caps = alu_gpio_Caps();

  switch (state) {

  case ALU_IDLE:
    break;

  case ALU_PREPARE:
    /* 4-1 랜덤 입력: bits < 8 이면 A/B 하위 bits 만, 사용 안 하는 핀 비트는 0 */
    cur_in.a  = (uint8_t)(rng_Bits(bits) & caps->a_mask);
    cur_in.b  = (uint8_t)(rng_Bits(bits) & caps->b_mask);
    cur_in.op = (op_sel < 0) ? pick_op() : (uint8_t)op_sel;
    if (cur_in.op == ALU_OP_ARITH) {
      cur_in.carry_in        = rng_Bits(1) & ( caps->ctrl_mask       & 1u);
      cur_in.from_flag_carry = rng_Bits(1) & ((caps->ctrl_mask >> 1) & 1u);
      cur_in.invert_carry    = rng_Bits(1) & ((caps->ctrl_mask >> 2) & 1u);
      cur_in.sign            = rng_Bits(1) & ((caps->ctrl_mask >> 3) & 1u);
    } else {
      /* 논리 연산에서는 가산 관련 제어(Carry/Sign)는 0 으로 고정 */
      cur_in.carry_in = cur_in.from_flag_carry = cur_in.invert_carry = cur_in.sign = 0;
    }
    /* 4-2 기대값 + 비교 대상 제한(사용 안 하는 핀은 don't care) */
    alu_Model(&cur_in, &cur_exp);
    cur_exp.result_mask &= caps->res_mask;
    cur_exp.sign_valid  &= (caps->flag_mask >> 0) & 1u;
    cur_exp.carry_valid &= (caps->flag_mask >> 1) & 1u;
    cur_exp.zero_valid  &= (caps->flag_mask >> 2) & 1u;
    /* 4-3 핀 구동 */
    alu_gpio_Drive(&cur_in);
    t_start = millis();
    state = ALU_SETTLE;
    break;

  case ALU_SETTLE:
    /* 4-4 릴레이 안정화 대기 (논블로킹) */
    if ((uint32_t)(millis() - t_start) >= settle_ms) state = ALU_EVALUATE;
    break;

  case ALU_EVALUATE: {
    /* 4-5, 4-6 샘플링 + 비교 + 행 출력 */
    alu_output_t act;
    alu_gpio_Sample(&act);
    done++;
    if (alu_report_Row(done, &cur_in, &cur_exp, &act, caps)) pass_cnt++; else fail_cnt++;
    state = (done >= count) ? ALU_FINISH : ALU_PREPARE;   /* 4-7 반복 */
    break;
  }

  case ALU_FINISH:
    alu_gpio_Safe();
    alu_report_Summary(done, pass_cnt, fail_cnt, aborted);
    state = ALU_IDLE;
    break;
  }
}
