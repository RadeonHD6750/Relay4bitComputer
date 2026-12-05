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

int alu_Request(uint8_t b, uint16_t c, uint16_t s, int8_t op_filter)
{
  if (state != ALU_IDLE) return -1;
  bits = b; count = c; settle_ms = s; op_sel = op_filter;
  done = pass_cnt = fail_cnt = 0;
  aborted = 0;
  alu_report_Begin(bits, count, settle_ms, op_sel);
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
  switch (state) {

  case ALU_IDLE:
    break;

  case ALU_PREPARE:
    /* 4-1 랜덤 입력 (bits < 8 이면 A/B 하위 bits 만, 상위 0 — 하드웨어는 8bit 고정) */
    cur_in.a               = rng_Bits(bits);
    cur_in.b               = rng_Bits(bits);
    cur_in.op              = (op_sel < 0) ? rng_Range(ALU_OP_COUNT) : (uint8_t)op_sel;
    if (cur_in.op == ALU_OP_ARITH) {
      cur_in.carry_in        = rng_Bits(1);
      cur_in.from_flag_carry = rng_Bits(1);
      cur_in.invert_carry    = rng_Bits(1);
      cur_in.sign            = rng_Bits(1);
    } else {
      /* 논리 연산에서는 가산 관련 제어(Carry/Sign)는 0 으로 고정 */
      cur_in.carry_in = cur_in.from_flag_carry = cur_in.invert_carry = cur_in.sign = 0;
    }
    /* 4-2 기대값 */
    alu_Model(&cur_in, &cur_exp);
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
    if (alu_report_Row(done, &cur_in, &cur_exp, &act)) pass_cnt++; else fail_cnt++;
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
