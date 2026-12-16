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

/* 벡터 모드(:alu vec / :alu walk) */
static uint8_t            vec_mode;
static const alu_input_t *vec_list;
static uint16_t           vec_n, vec_idx;
static alu_input_t        vec_single;

#define V(A,B,CI,FC,IC,SG,OP) { (A),(B),(OP),(CI),(FC),(IC),(SG) }
#define VA(i) V((1u<<(i)),0,0,0,0,0,ALU_OP_ARITH)
#define VB(i) V(0,(1u<<(i)),0,0,0,0,ALU_OP_ARITH)
static const alu_input_t walk_list[] = {
  V(0,0,0,0,0,0,ALU_OP_ARITH),                    /* 전부 0 */
  VA(0),VA(1),VA(2),VA(3),VA(4),VA(5),VA(6),VA(7),   /* A 한 비트씩 (B=0) */
  VB(0),VB(1),VB(2),VB(3),VB(4),VB(5),VB(6),VB(7),   /* B 한 비트씩 (A=0) */
  V(0,0,1,0,0,0,ALU_OP_ARITH),                    /* Carry-in 만 */
  V(0,0,0,1,0,0,ALU_OP_ARITH),                    /* From Flag 만 */
  V(0,0,0,0,1,0,ALU_OP_ARITH),                    /* Invert 만 */
  V(0,0,0,0,0,1,ALU_OP_ARITH),                    /* Sign 만 */
  V(0xA5,0x5A,0,0,0,0,ALU_OP_XOR),
  V(0xA5,0x5A,0,0,0,0,ALU_OP_OR),
  V(0xA5,0x5A,0,0,0,0,ALU_OP_AND),
  V(0xA5,0x5A,0,0,0,0,ALU_OP_NOT)
};
#define WALK_N (sizeof(walk_list) / sizeof(walk_list[0]))

/* carry: 캐리 전파(리플) / 캐리 주입 / 감산 점검 */
static const alu_input_t carry_list[] = {
  V(0x01,0x01,0,0,0,0,ALU_OP_ARITH),              /* 01+01 = 02 */
  V(0x03,0x01,0,0,0,0,ALU_OP_ARITH),              /* 03+01 = 04 */
  V(0x0F,0x01,0,0,0,0,ALU_OP_ARITH),              /* 0F+01 = 10 (bit3 -> bit4) */
  V(0x1F,0x01,0,0,0,0,ALU_OP_ARITH),              /* 1F+01 = 20 */
  V(0x3F,0x01,0,0,0,0,ALU_OP_ARITH),              /* 3F+01 = 40 */
  V(0x7F,0x01,0,0,0,0,ALU_OP_ARITH),              /* 7F+01 = 80 */
  V(0xFF,0x01,0,0,0,0,ALU_OP_ARITH),              /* FF+01 = 00, C=1, Z=1 */
  V(0x00,0x00,1,0,0,0,ALU_OP_ARITH),              /* CI: 00+0+1 = 01 */
  V(0x01,0x00,1,0,0,0,ALU_OP_ARITH),              /* 01+0+1 = 02 */
  V(0x0F,0x00,1,0,0,0,ALU_OP_ARITH),              /* 0F+0+1 = 10 */
  V(0xFF,0x00,1,0,0,0,ALU_OP_ARITH),              /* FF+0+1 = 00, C=1 */
  V(0x01,0x00,0,1,0,0,ALU_OP_ARITH),              /* FC 만: 01+1 = 02 */
  V(0x01,0x00,0,0,1,0,ALU_OP_ARITH),              /* IC 만: 01+1 = 02 */
  V(0x01,0x00,0,1,1,0,ALU_OP_ARITH),              /* FC^IC = 0: 01 */
  V(0x05,0x03,1,0,0,1,ALU_OP_ARITH),              /* 5-3 = 02 (SG=1, CI=1) */
  V(0x05,0x05,1,0,0,1,ALU_OP_ARITH)               /* 5-5 = 00, C=1, Z=1 */
};
#define CARRY_N (sizeof(carry_list) / sizeof(carry_list[0]))

/* op: 연산자 핀 식별 — A=F0, B=CC 에서 ARI=BC(C=1) XOR=3C OR=FC AND=C0 NOT(~A)=0F */
static const alu_input_t op_list[] = {
  V(0xF0,0xCC,0,0,0,0,ALU_OP_ARITH),
  V(0xF0,0xCC,0,0,0,0,ALU_OP_XOR),
  V(0xF0,0xCC,0,0,0,0,ALU_OP_OR),
  V(0xF0,0xCC,0,0,0,0,ALU_OP_AND),
  V(0xF0,0xCC,0,0,0,0,ALU_OP_NOT)
};
#define OP_N (sizeof(op_list) / sizeof(op_list[0]))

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
  vec_mode = 0;
  done = pass_cnt = fail_cnt = 0;
  aborted = 0;
  alu_report_Begin(bits, count, settle_ms, op_sel, alu_gpio_Caps());
  state = ALU_PREPARE;
  return 0;
}

static int start_vectors(const alu_input_t *list, uint16_t n, uint16_t s, const char *title)
{
  vec_mode = 1; vec_list = list; vec_n = n; vec_idx = 0;
  bits = 8; count = n; settle_ms = s; op_sel = -1;
  done = pass_cnt = fail_cnt = 0;
  aborted = 0;
  alu_report_BeginVec(title, settle_ms, alu_gpio_Caps());
  state = ALU_PREPARE;
  return 0;
}

int alu_RequestVec(const alu_input_t *in, uint16_t s)
{
  if (state != ALU_IDLE) return -1;
  if (!alu_OpUsable(in->op)) return -2;
  vec_single = *in;
  return start_vectors(&vec_single, 1, s, "vec");
}

int alu_RequestWalk(uint16_t s, uint8_t set)
{
  if (state != ALU_IDLE) return -1;
  if (set == ALU_WALK_CARRY) return start_vectors(carry_list, (uint16_t)CARRY_N, s, "walk carry");
  if (set == ALU_WALK_OP)    return start_vectors(op_list,    (uint16_t)OP_N,    s, "walk op");
  return start_vectors(walk_list, (uint16_t)WALK_N, s, "walk");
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
    if (vec_mode) {
      /* 사용 안 하는 OP 의 벡터는 건너뜀 */
      while (vec_idx < vec_n && !alu_OpUsable(vec_list[vec_idx].op)) vec_idx++;
      if (vec_idx >= vec_n) { state = ALU_FINISH; break; }
      cur_in   = vec_list[vec_idx++];
      cur_in.a = (uint8_t)(cur_in.a & caps->a_mask);
      cur_in.b = (uint8_t)(cur_in.b & caps->b_mask);
      count = vec_n;
      goto have_input;
    }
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
have_input:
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
    state = (!vec_mode && done >= count) ? ALU_FINISH : ALU_PREPARE;   /* 4-7 반복 (벡터 모드는 PREPARE 가 종료 판단) */
    break;
  }

  case ALU_FINISH:
    alu_gpio_Safe();
    alu_report_Summary(done, pass_cnt, fail_cnt, aborted);
    state = ALU_IDLE;
    break;
  }
}
