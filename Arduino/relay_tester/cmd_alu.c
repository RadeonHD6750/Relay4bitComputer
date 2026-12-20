#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cmd_alu.h"
#include "alu_task.h"
#include "alu_model.h"
#include "alu_gpio.h"
#include "register_task.h"
#include "alu_report.h"
#include "serial_port.h"
#include "test_config.h"

static int parse_uint(const char *s, unsigned long min, unsigned long max, unsigned long *out)
{
  char *end;
  unsigned long v = strtoul(s, &end, 10);
  if (*s == '\0' || *end != '\0' || v < min || v > max) return -1;
  *out = v;
  return 0;
}

/* 0x.. 16진 또는 10진 */
static int parse_num(const char *s, unsigned long min, unsigned long max, unsigned long *out)
{
  char *end;
  unsigned long v = strtoul(s, &end, 0);
  if (*s == '\0' || *end != '\0' || v < min || v > max) return -1;
  *out = v;
  return 0;
}

/* "arith|xor|or|and|not|all" -> alu_op_t (all = -1). 실패 시 -2 */
static int parse_op(const char *s)
{
  static const char *const names[] = { "arith", "xor", "or", "and", "not" };
  if (strcmp(s, "all") == 0) return -1;
  for (int i = 0; i < ALU_OP_COUNT; i++)
    if (strcmp(s, names[i]) == 0) return i;
  return -2;
}

int cmd_alu_Handler(int argc, char **argv)
{
  unsigned long bits, count, settle = ALU_SETTLE_MS_DEFAULT;
  int op = -1;

  if (argc == 2 && strcmp(argv[1], "pins") == 0) {
    alu_report_Pins();
    return 0;
  }
  if (argc >= 2 && strcmp(argv[1], "limit") == 0) {         /* :alu limit [n]  (0 = 제한 없음) */
    unsigned long v;
    if (argc == 2) {
      sp_Printf("coil limit = %u (동시 ON 채널 최대, 0 = 제한 없음)\r\n", (unsigned)alu_GetCoilLimit());
      return 0;
    }
    if (argc != 3 || parse_num(argv[2], 0, 30UL, &v) != 0) {
      sp_Print("usage: :alu limit [0..30]   (0 = 제한 없음, 기본 7 = 500mA 예산)\r\n");
      return -1;
    }
    alu_SetCoilLimit((uint8_t)v);
    sp_Printf("coil limit = %u\r\n", (unsigned)alu_GetCoilLimit());
    return 0;
  }
  if (argc == 2 && strcmp(argv[1], "stop") == 0) {       /* 유지(hold) 중인 벡터 해제 */
    if (alu_Stop() == 0) sp_Print("ALU hold released (all ALU drive pins -> relay OFF)\r\n");
    else                 sp_Print("nothing held\r\n");
    return 0;
  }

  /* ---- 진단용 서브커맨드 ---- */
  if (argc >= 2 && strcmp(argv[1], "inv") == 0) {          /* :alu inv [name 0|1] */
    if (argc == 2) { alu_gpio_PrintInvert(); return 0; }
    unsigned long v;
    if (argc != 4 || parse_num(argv[3], 0, 1, &v) != 0 || alu_gpio_SetInvert(argv[2], (uint8_t)v) != 0) {
      sp_Print("usage: :alu inv [a|b|ci|fc|ic|sg|op|res|sign|carry|zero|all|rd  0|1]\r\n"
               "  all = 구동 신호 전체(a b ci fc ic sg op),  rd = 읽기 신호 전체(res sign carry zero)\r\n");
      return -1;
    }
    alu_gpio_PrintInvert();
    return 0;
  }
  if (argc >= 2 && (strcmp(argv[1], "walk") == 0 || strcmp(argv[1], "vec") == 0)) {
    unsigned long set = ALU_SETTLE_MS_DEFAULT;
    int is_walk = (strcmp(argv[1], "walk") == 0);
    if (register_IsBusy()) { sp_Print("ERR: another test is running (use :abort)\r\n"); return -1; }
    if (is_walk) {                                           /* :alu walk [settle_ms] [base|carry|op] (순서 무관) */
      uint8_t wset = ALU_WALK_BASE;
      for (int i = 2; i < argc; i++) {
        unsigned long v;
        if (parse_num(argv[i], 0, 60000UL, &v) == 0)          set = v;
        else if (strcmp(argv[i], "base") == 0)                wset = ALU_WALK_BASE;
        else if (strcmp(argv[i], "carry") == 0)               wset = ALU_WALK_CARRY;
        else if (strcmp(argv[i], "op") == 0)                  wset = ALU_WALK_OP;
        else { sp_Print("usage: :alu walk [settle_ms] [base|carry|op]\r\n"); return -1; }
      }
      if (alu_RequestWalk((uint16_t)set, wset) != 0) { sp_Print("ERR: ALU test already running (use :abort)\r\n"); return -1; }
      return 0;
    }
    /* :alu vec A B CI FC IC SG OP [settle_ms] [hold]   (A,B: 0x.. 또는 10진, OP: arith|xor|or|and|not)
     *   hold : 1회 측정 후 핀 구동을 유지 (배선 점검용). 해제는 :alu stop */
    unsigned long a, b, ci, fc, ic, sg;
    int vop;
    uint8_t hold = 0;
    if (argc < 9 || argc > 11
        || parse_num(argv[2], 0, 255, &a)  != 0 || parse_num(argv[3], 0, 255, &b)  != 0
        || parse_num(argv[4], 0, 1, &ci)   != 0 || parse_num(argv[5], 0, 1, &fc)   != 0
        || parse_num(argv[6], 0, 1, &ic)   != 0 || parse_num(argv[7], 0, 1, &sg)   != 0
        || (vop = parse_op(argv[8])) < 0) {
      sp_Print("usage: :alu vec <A> <B> <CI> <FC> <IC> <SG> <arith|xor|or|and|not> [settle_ms] [hold]\r\n");
      return -1;
    }
    for (int i = 9; i < argc; i++) {                       /* settle_ms 와 hold 는 순서 무관 */
      if (strcmp(argv[i], "hold") == 0)                     hold = 1;
      else if (parse_num(argv[i], 0, 60000UL, &set) != 0) {
        sp_Print("usage: :alu vec <A> <B> <CI> <FC> <IC> <SG> <arith|xor|or|and|not> [settle_ms] [hold]\r\n");
        return -1;
      }
    }
    alu_input_t in = { (uint8_t)a, (uint8_t)b, (uint8_t)vop, (uint8_t)ci, (uint8_t)fc, (uint8_t)ic, (uint8_t)sg };
    int r = alu_RequestVec(&in, (uint16_t)set, hold);
    if (r == -1) { sp_Print("ERR: ALU test already running or holding (use :alu stop / :abort)\r\n"); return -1; }
    if (r == -2) { sp_Print("ERR: that OP pin is unused (see ALU_UNUSED_PIN_LIST in alu_pins.h)\r\n"); return -1; }
    if (r == -4) { sp_Printf("ERR: 동시 ON 채널 초과 (제한 %u) - 입력을 줄이거나 :alu limit 으로 조정\r\n", (unsigned)alu_GetCoilLimit()); return -1; }
    return 0;
  }

  if (argc < 3 || argc > 5) {
    sp_Print("usage: :alu <bits 1-8> <count 1-65535> [settle_ms] [arith|xor|or|and|not|all]  |  :alu pins\r\n");
    return -1;
  }
  if (parse_uint(argv[1], 1, 8, &bits) != 0) {
    sp_Print("ERR: bits must be 1..8\r\n");
    return -1;
  }
  if (parse_uint(argv[2], 1, 65535UL, &count) != 0) {
    sp_Print("ERR: count must be 1..65535\r\n");
    return -1;
  }
  if (argc >= 4 && parse_uint(argv[3], 0, 60000UL, &settle) != 0) {
    sp_Print("ERR: settle_ms must be 0..60000\r\n");
    return -1;
  }
  if (argc == 5) {
    op = parse_op(argv[4]);
    if (op == -2) {
      sp_Print("ERR: op must be arith|xor|or|and|not|all\r\n");
      return -1;
    }
  }

  if (register_IsBusy()) {
    sp_Print("ERR: another test is running (use :abort)\r\n");
    return -1;
  }
  int rc = alu_Request((uint8_t)bits, (uint16_t)count, (uint16_t)settle, (int8_t)op);
  if (rc == -1) { sp_Print("ERR: ALU test already running (use :abort)\r\n"); return -1; }
  if (rc == -2) { sp_Print("ERR: that OP pin is unused (see ALU_UNUSED_PIN_LIST in alu_pins.h)\r\n"); return -1; }
  if (rc == -3) { sp_Print("ERR: no usable OP pin (see ALU_UNUSED_PIN_LIST in alu_pins.h)\r\n"); return -1; }
  return 0;
}
