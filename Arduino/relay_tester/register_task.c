#include <Arduino.h>
#include "register_task.h"
#include "register_gpio.h"
#include "register_report.h"
#include "rng_util.h"

/*
 * 1회 테스트 = WRITE(settle) -> IDLE(settle) -> READ(settle) 후 샘플링
 *   WRITE : Data 구동 + Write=1
 *   IDLE  : Write=0, Data 버스 LOW 구동, Read=0   (write 후 유휴 구간)
 *   READ  : Data 버스 해제(입력) 후 Read=1, 구간 끝에서 Data 샘플링 후 Read=0
 */
typedef enum {
  REG_IDLE = 0,
  REG_PREPARE,
  REG_WRITE,
  REG_HOLD,
  REG_READ,
  REG_EVALUATE,
  REG_FINISH
} reg_state_t;

static reg_state_t state = REG_IDLE;
static uint8_t     bits, mask, aborted, have_prev, prev_val, cur_val;
static uint16_t    count, done, pass_cnt, fail_cnt, settle_ms;
static uint32_t    t_start;

void register_Init(void)
{
  register_gpio_Init();
  rng_Init();
  state = REG_IDLE;
}

int register_Request(uint8_t b, uint16_t c, uint16_t s)
{
  if (state != REG_IDLE) return -1;
  bits = b; count = c; settle_ms = s;
  mask = (uint8_t)((1u << bits) - 1u);
  done = pass_cnt = fail_cnt = 0;
  aborted = 0;
  have_prev = 0;
  register_report_Begin(bits, count, settle_ms);
  state = REG_PREPARE;
  return 0;
}

void register_Abort(void)
{
  if (state == REG_IDLE) return;
  aborted = 1;
  state = REG_FINISH;
  register_Task();                 /* 즉시 종료 처리(요약 출력, 핀 안전 상태) */
}

uint8_t register_IsBusy(void) { return state != REG_IDLE; }

static uint8_t elapsed_ok(void)
{
  return (uint32_t)(millis() - t_start) >= settle_ms;
}

void register_Task(void)
{
  switch (state) {

  case REG_IDLE:
    break;

  case REG_PREPARE:
    cur_val = rng_Bits(bits);
    /* 이전 값과 같으면 write 실패를 구분할 수 없으므로 반드시 다른 값 사용 */
    if (have_prev && cur_val == prev_val)
      cur_val = (uint8_t)((cur_val + 1u + rng_Range(mask)) & mask);
    register_gpio_BeginWrite(bits, cur_val);
    t_start = millis();
    state = REG_WRITE;
    break;

  case REG_WRITE:
    if (elapsed_ok()) {
      register_gpio_EndWrite(bits);          /* 유휴 구간 시작 */
      t_start = millis();
      state = REG_HOLD;
    }
    break;

  case REG_HOLD:
    if (elapsed_ok()) {
      register_gpio_BeginRead(bits);             /* Read=1 */
      t_start = millis();
      state = REG_READ;
    }
    break;

  case REG_READ:
    if (elapsed_ok()) state = REG_EVALUATE;
    break;

  case REG_EVALUATE: {
    uint8_t rd = register_gpio_Sample(bits);
    register_gpio_EndRead(bits);
    done++;
    if (register_report_Row(done, bits, cur_val, rd)) pass_cnt++; else fail_cnt++;
    prev_val = cur_val;
    have_prev = 1;
    state = (done >= count) ? REG_FINISH : REG_PREPARE;
    break;
  }

  case REG_FINISH:
    register_gpio_Safe(bits);
    register_report_Summary(done, pass_cnt, fail_cnt, aborted);
    state = REG_IDLE;
    break;
  }
}
