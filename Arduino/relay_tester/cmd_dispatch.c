#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include "cmd_dispatch.h"
#include "cmd_alu.h"
#include "alu_task.h"
#include "cmd_register.h"
#include "cmd_pinstate.h"
#include "register_task.h"
#include "serial_port.h"
#include "test_config.h"

typedef int (*cmd_handler_t)(int argc, char **argv);

typedef struct {
  const char   *name;
  cmd_handler_t handler;     /* NULL = 아직 미구현 (자리만 확보) */
} cmd_entry_t;

/* 새 모듈 추가: cmd_xxx.c/h 를 만들고 아래 handler 를 연결 */
static const cmd_entry_t cmd_table[] = {
  { ":alu",        cmd_alu_Handler },
  { ":decoder",    NULL },
  { ":logicblock", NULL },
  { ":register",   cmd_register_Handler },
  { ":pinstate",   cmd_pinstate_Handler },
};
#define CMD_COUNT (sizeof(cmd_table) / sizeof(cmd_table[0]))

static void print_help(void)
{
  sp_Print("Commands:\r\n");
  sp_Print("  :alu <bits 1-8> <count 1-65535> [settle_ms] [op]   ALU test (op: arith|xor|or|and|not|all, default all)\r\n");
  sp_Print("  :alu walk [settle_ms] [base|carry|op]          fixed probe vectors (base: walking 1s/controls/logic, carry: ripple/subtract, op: identify OP pins)\r\n");
  sp_Print("  :alu vec A B CI FC IC SG op [settle_ms]        run one vector (A,B: 0x.. or decimal)\r\n");
  sp_Print("  :alu inv [name 0|1]                            invert logic of one signal (a b ci fc ic sg op res sign carry zero all rd)\r\n");
  sp_Print("  :alu pins                                      show ALU pin map\r\n");
  sp_Print("  :register [bits=4] [count=10] [settle_ms=50]   register write/read test\r\n");
  sp_Print("  :register pins                                 show register pin map\r\n");
  sp_Print("  :decoder / :logicblock                         (not implemented)\r\n");
  sp_Print("  :pinstate                                      show current level of every pin (idle check)\r\n");
  sp_Print("  :abort                                         stop running test\r\n");
  sp_Print("  :help                                          this help\r\n");
}

void cmd_Dispatch(char *line)
{
  char *argv[CMD_ARGV_MAX];
  int   argc = 0;
  char *p = line;

  /* 공백 기준 토큰 분리 (제자리) */
  while (*p && argc < CMD_ARGV_MAX) {
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) break;
    argv[argc++] = p;
    while (*p && !isspace((unsigned char)*p)) p++;
    if (*p) *p++ = '\0';
  }
  if (argc == 0) return;

  for (char *q = argv[0]; *q; q++) *q = (char)tolower((unsigned char)*q);

  if (strcmp(argv[0], ":help") == 0)  { print_help(); return; }
  if (strcmp(argv[0], ":abort") == 0) {
    if (alu_IsBusy() || register_IsBusy()) { alu_Abort(); register_Abort(); }
    else sp_Print("nothing running\r\n");
    return;
  }

  for (uint8_t i = 0; i < CMD_COUNT; i++) {
    if (strcmp(argv[0], cmd_table[i].name) == 0) {
      if (cmd_table[i].handler == NULL) {
        sp_Printf("%s: not implemented yet\r\n", argv[0]);
      } else {
        cmd_table[i].handler(argc, argv);
      }
      return;
    }
  }
  sp_Printf("ERR: unknown command '%s' (try :help)\r\n", argv[0]);
}
