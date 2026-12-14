#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cmd_alu.h"
#include "alu_task.h"
#include "alu_model.h"
#include "register_task.h"
#include "alu_report.h"
#include "serial_port.h"

static int parse_uint(const char *s, unsigned long min, unsigned long max, unsigned long *out)
{
  char *end;
  unsigned long v = strtoul(s, &end, 10);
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
