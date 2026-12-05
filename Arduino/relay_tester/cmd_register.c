#include <stdlib.h>
#include <string.h>
#include "cmd_register.h"
#include "register_task.h"
#include "register_report.h"
#include "alu_task.h"
#include "serial_port.h"

static int parse_uint(const char *s, unsigned long min, unsigned long max, unsigned long *out)
{
  char *end;
  unsigned long v = strtoul(s, &end, 10);
  if (*s == '\0' || *end != '\0' || v < min || v > max) return -1;
  *out = v;
  return 0;
}

int cmd_register_Handler(int argc, char **argv)
{
  unsigned long bits = REG_DEFAULT_BITS, count = REG_DEFAULT_COUNT, settle = REG_SETTLE_MS_DEFAULT;

  if (argc == 2 && strcmp(argv[1], "pins") == 0) {
    register_report_Pins();
    return 0;
  }
  if (argc > 4) {
    sp_Print("usage: :register [bits 1-8] [count 1-65535] [settle_ms]  |  :register pins\r\n");
    return -1;
  }
  if (argc >= 2 && parse_uint(argv[1], 1, 8, &bits) != 0) {
    sp_Print("ERR: bits must be 1..8\r\n");
    return -1;
  }
  if (argc >= 3 && parse_uint(argv[2], 1, 65535UL, &count) != 0) {
    sp_Print("ERR: count must be 1..65535\r\n");
    return -1;
  }
  if (argc >= 4 && parse_uint(argv[3], 0, 60000UL, &settle) != 0) {
    sp_Print("ERR: settle_ms must be 0..60000\r\n");
    return -1;
  }
  if (alu_IsBusy()) {
    sp_Print("ERR: another test is running (use :abort)\r\n");
    return -1;
  }
  if (register_Request((uint8_t)bits, (uint16_t)count, (uint16_t)settle) != 0) {
    sp_Print("ERR: register test already running (use :abort)\r\n");
    return -1;
  }
  return 0;
}
