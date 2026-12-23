#include <stdlib.h>
#include <string.h>
#include "cmd_mem.h"
#include "mem_task.h"
#include "mem_store.h"
#include "mem_pins.h"
#include "alu_task.h"
#include "register_task.h"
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

static void print_pins(void)
{
  sp_Print("[메모리 모드 핀 맵]  (:mem 실행 중에는 ALU/Register 핀을 메모리가 사용)\r\n");
  sp_Print("  프로그램 주소 PA[7:0] : D22 24 26 28 30 32 34 36   (LSB=D22)\r\n");
  sp_Print("  프로그램 데이터 PD[15:0]: D23 25 27 ... 53         (LSB=D23, 읽기 출력)\r\n");
  sp_Print("  데이터 주소 DA[7:0]   : D14 15 16 17 18 19 20 21   (LSB=D14)\r\n");
  sp_Print("  데이터 데이터 DD[7:0] : D38 40 42 44 46 48 50 52   (LSB=D38)\r\n");
  sp_Print("  제어: PROG_READ=A8(D62)  PROG_EN=A9(D63)\r\n");
  sp_Print("        DATA_READ=A10(D64) DATA_WRITE=A11(D65) DATA_EN=A12(D66)\r\n");
}

int cmd_mem_Handler(int argc, char **argv)
{
  unsigned long settle = MEM_SETTLE_MS_DEFAULT;
  uint8_t load_user = 0, init = 0, settle_given = 0;

  if (argc == 2 && strcmp(argv[1], "stop") == 0) {
    if (!mem_IsActive()) {
      sp_Print("mem: not running\r\n");
      return 0;
    }
    mem_Stop();
    alu_Init();        /* ALU/Register 핀을 다시 자기 상태로 되돌림 */
    register_Init();
    sp_Print("mem stopped\r\n");
    return 0;
  }
  if (argc == 2 && strcmp(argv[1], "pins") == 0) {
    print_pins();
    return 0;
  }

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "user") == 0) {
      load_user = 1;
    } else if (strcmp(argv[i], "init") == 0) {
      init = 1;
    } else if (parse_uint(argv[i], 0, 60000UL, &settle) == 0) {
      settle_given = 1;
    } else {
      sp_Print("usage: :mem [init] [user] [settle_ms]  |  :mem stop  |  :mem pins\r\n");
      return -1;
    }
  }

  /* 내용 적재는 실행 중이어도 허용 (저장소만 바뀐다) */
  if (init) mem_store_Random();
  if (load_user) mem_store_LoadUser();

  if (mem_IsActive()) {
    if (settle_given) sp_Print("ERR: mem already running (use :mem stop to change settle)\r\n");
    else sp_Print("mem: running, store updated\r\n");
    return 0;
  }

  if (alu_IsBusy() || register_IsBusy()) {
    sp_Print("ERR: ALU/Register test is running (use :abort)\r\n");
    return -1;
  }

  mem_Start((uint16_t)settle);
  sp_Printf("mem started (program 256x16, data 256x8, settle=%lums)%s\r\n",
            settle, load_user ? " [user]" : "");
  return 0;
}
