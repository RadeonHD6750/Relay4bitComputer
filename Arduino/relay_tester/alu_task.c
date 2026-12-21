#include <Arduino.h>
#include "alu_task.h"
#include "alu_model.h"
#include "alu_gpio.h"
#include "alu_report.h"
#include "rng_util.h"
#include "serial_port.h"
#include "test_config.h"

typedef enum {
  ALU_IDLE = 0,
  ALU_PREPARE,
  ALU_SETTLE,
  ALU_EVALUATE,
  ALU_FINISH,
  ALU_HOLD          /* 벡터를 구동한 채 유지 (:alu stop 전까지) */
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
static uint8_t            hold_mode;      /* 1 = 벡터 1회 실행 후 핀 구동 유지 */
static uint8_t            coil_limit = COIL_LIMIT_DEFAULT;   /* 동시 ON 허용 채널 수 (255 = 무제한) */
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
  V(0x01,0x00,0,1,1,0,ALU_OP_ARITH),              /* (CI^FC)|IC = 1: 02 */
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
  hold_mode = 0;
  vec_mode = 1; vec_list = list; vec_n = n; vec_idx = 0;
  bits = 8; count = n; settle_ms = s; op_sel = -1;
  done = pass_cnt = fail_cnt = 0;
  aborted = 0;
  alu_report_BeginVec(title, settle_ms, alu_gpio_Caps());
  state = ALU_PREPARE;
  return 0;
}

int alu_RequestVec(const alu_input_t *in, uint16_t s, uint8_t hold)
{
  if (state != ALU_IDLE) return -1;
  if (!alu_OpUsable(in->op)) return -2;
  vec_single = *in;
  vec_single.a = (uint8_t)(in->a & alu_gpio_Caps()->a_mask);
  vec_single.b = (uint8_t)(in->b & alu_gpio_Caps()->b_mask);
  if (alu_gpio_CountOn(&vec_single) > coil_limit) return -4;
  int r = start_vectors(&vec_single, 1, s, "vec");
  hold_mode = hold ? 1 : 0;
  return r;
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
  if (state == ALU_HOLD) { hold_mode = 0; alu_gpio_Safe(); state = ALU_IDLE; return; }
  aborted = 1;
  state = ALU_FINISH;
  alu_Task();                 /* 즉시 종료 처리(요약 출력, 핀 안전 상태) */
}

/* :alu stop -- 유지 중인 신호를 풀고 안전 상태(릴레이 OFF)로 복귀 */
int alu_Stop(void)
{
  if (state == ALU_HOLD) {
    hold_mode = 0;
    alu_gpio_Safe();
    state = ALU_IDLE;
    return 0;
  }
  return -1;
}

void alu_SetCoilLimit(uint8_t n) { coil_limit = (n == 0) ? 255 : n; }
uint8_t alu_GetCoilLimit(void) { return (coil_limit == 255) ? 0 : coil_limit; }

uint8_t alu_IsBusy(void) { return state != ALU_IDLE; }
uint8_t alu_IsHolding(void) { return state == ALU_HOLD; }

/* 랜덤 입력 생성 (동시 ON 제한 내에서)
 *  - 신호 순서(A/B 비트, 제어 신호)를 매번 무작위로 섞는다 (예: Sign -> A0 -> B3 ...)
 *  - 순서대로 각 신호에 무작위 0/1 을 정하고, 1 이면 켜 본다
 *  - 켠 뒤 ON 채널 수가 coil_limit 을 넘으면 그 신호는 되돌려 0 으로 둔다 (= 누계가 limit 에서 멈춤)
 *  OP 는 호출 전에 정해 두며, 그 ON 채널은 처음부터 누계에 포함된다. */
static void gen_random_input(alu_input_t *in, const alu_caps_t *caps, uint8_t bits)
{
  uint8_t items[20];
  uint8_t n = 0;

  in->a = 0; in->b = 0;
  in->carry_in = in->from_flag_carry = in->invert_carry = in->sign = 0;

  for (uint8_t i = 0; i < bits && i < 8; i++) {
    if ((caps->a_mask >> i) & 1u) items[n++] = i;
    if ((caps->b_mask >> i) & 1u) items[n++] = (uint8_t)(8 + i);
  }
  if (in->op == ALU_OP_ARITH) {                       /* 가산 계열만 제어 신호 사용 */
    for (uint8_t i = 0; i < 4; i++)
      if ((caps->ctrl_mask >> i) & 1u) items[n++] = (uint8_t)(16 + i);
  }

  /* Fisher-Yates 셔플: 신호 생성 순서 자체를 무작위로 */
  for (uint8_t i = n; i > 1; i--) {
    uint8_t j = rng_Range(i);
    uint8_t t = items[i - 1];
    items[i - 1] = items[j];
    items[j] = t;
  }

  for (uint8_t k = 0; k < n; k++) {
    uint8_t it = items[k];
    if (!rng_Bits(1)) continue;                       /* 이 신호는 0 */
    /* 1 로 켜 보고, 누계가 limit 을 넘으면 되돌린다 */
    if      (it < 8)  in->a |= (uint8_t)(1u << it);
    else if (it < 16) in->b |= (uint8_t)(1u << (it - 8));
    else if (it == 16) in->carry_in = 1;
    else if (it == 17) in->from_flag_carry = 1;
    else if (it == 18) in->invert_carry = 1;
    else               in->sign = 1;
    if (coil_limit < 255 && alu_gpio_CountOn(in) > coil_limit) {
      if      (it < 8)  in->a &= (uint8_t)~(1u << it);
      else if (it < 16) in->b &= (uint8_t)~(1u << (it - 8));
      else if (it == 16) in->carry_in = 0;
      else if (it == 17) in->from_flag_carry = 0;
      else if (it == 18) in->invert_carry = 0;
      else               in->sign = 0;
    }
  }
}

void alu_Task(void)
{
  const alu_caps_t *caps = alu_gpio_Caps();

  switch (state) {

  case ALU_IDLE:
    break;

  case ALU_PREPARE: {
    if (vec_mode) {
      /* 사용 안 하는 OP 의 벡터, 동시 ON 채널 수(coil_limit) 초과 벡터는 건너뜀 */
      uint8_t ok = 0;
      while (vec_idx < vec_n) {
        if (!alu_OpUsable(vec_list[vec_idx].op)) { vec_idx++; continue; }
        cur_in   = vec_list[vec_idx];
        cur_in.a = (uint8_t)(cur_in.a & caps->a_mask);
        cur_in.b = (uint8_t)(cur_in.b & caps->b_mask);
        vec_idx++;
        uint8_t on = alu_gpio_CountOn(&cur_in);
        if (on <= coil_limit) { ok = 1; break; }
        sp_Printf("SKIP 벡터 %u: 동시 ON %u > 제한 %u\r\n", (unsigned)vec_idx, (unsigned)on, (unsigned)coil_limit);
      }
      if (!ok) { state = ALU_FINISH; break; }
      count = vec_n;
      goto have_input;
    }
    /* 4-1 랜덤 입력: bits < 8 이면 A/B 하위 bits 만, 사용 안 하는 핀 비트는 0.
     * 동시 ON 채널 수는 처음부터 coil_limit 안에 들도록 생성한다 (초과분은 무작위로 끈다). */
    cur_in.op = (op_sel < 0) ? pick_op() : (uint8_t)op_sel;
    gen_random_input(&cur_in, caps, bits);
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
  }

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
    if (hold_mode) { state = ALU_HOLD; break; }                       /* 1회 측정 후 구동 유지 */
    state = (!vec_mode && done >= count) ? ALU_FINISH : ALU_PREPARE;   /* 4-7 반복 (벡터 모드는 PREPARE 가 종료 판단) */
    break;
  }

  case ALU_HOLD:
    break;                                                            /* 구동 유지, :alu stop 으로만 해제 */

  case ALU_FINISH:
    alu_gpio_Safe();
    alu_report_Summary(done, pass_cnt, fail_cnt, aborted);
    state = ALU_IDLE;
    break;
  }
}
