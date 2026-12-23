#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <avr/pgmspace.h>
#include "cmd_dispatch.h"
#include "cmd_alu.h"
#include "alu_task.h"
#include "cmd_register.h"
#include "cmd_pinstate.h"
#include "register_task.h"
#include "cmd_mem.h"
#include "mem_task.h"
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
  { ":mem",        cmd_mem_Handler },
};
#define CMD_COUNT (sizeof(cmd_table) / sizeof(cmd_table[0]))

/*
 * 도움말 문자열은 AVR 플래시(PROGMEM)에 둔다 (Mega 2560 SRAM 절약).
 * 한 줄씩 버퍼로 복사해 출력하므로 줄 길이는 HELP_LINE_MAX 이하로 유지할 것.
 */
#define HELP_LINE_MAX 200

static const char help_00[] PROGMEM = "=== 릴레이 컴퓨터 테스터 명령어 도움말 ===";
static const char help_01[] PROGMEM = "명령은 대소문자 무관, 인자는 공백으로 구분. 각 명령 설명 뒤의 [ ] 는 생략 가능한 인자.";
static const char help_04[] PROGMEM = "※ 전원 제한: 동시 ON 채널 수를 :alu limit 으로 설정(기본 7, 0=무제한). 초과 벡터는 SKIP 으로 표시되고 실행되지 않는다.";
static const char help_02[] PROGMEM = "숫자 인자는 10진수 또는 0x.. 16진수(vec 의 A,B 만 해당) 로 입력.";
static const char help_03[] PROGMEM = "";

static const char help_10[] PROGMEM = "[ALU 테스트]";
static const char help_11[] PROGMEM = "  :alu <bits> <count> [settle_ms] [op]";
static const char help_12[] PROGMEM = "      랜덤 입력으로 ALU 를 count 회 검사한다.";
static const char help_13[] PROGMEM = "      bits      : 1~8. 사용할 하위 비트 수 (A/B 상위 비트는 0)";
static const char help_14[] PROGMEM = "      count     : 1~65535. 검사 횟수";
static const char help_15[] PROGMEM = "      settle_ms : 0~60000, 기본 50. 핀 구동 후 릴레이 안정화 대기 시간";
static const char help_16[] PROGMEM = "      op        : arith | xor | or | and | not | all (기본 all). all 이면 사용 가능한 연산 중 무작위 선택";
static const char help_17[] PROGMEM = "      예) :alu 8 100 80 arith   -> 8비트 덧셈/뺄셈 100회, 릴레이 안정화 80ms";
static const char help_18[] PROGMEM = "      각 행: A B 제어 OP -> 기대값 / 실제값, 불일치 행은 FAIL 로 표시, 마지막에 요약(PASS/FAIL 개수)";

static const char help_20[] PROGMEM = "  :alu walk [settle_ms] [base|carry|op]";
static const char help_21[] PROGMEM = "      고정 점검 벡터를 순서대로 실행한다. 인자는 순서 무관.";
static const char help_22[] PROGMEM = "      base  (기본) : 전부 0 -> A 1비트씩 -> B 1비트씩 -> 제어 신호 단독 -> XOR/OR/AND/NOT 확인";
static const char help_23[] PROGMEM = "      carry        : 캐리 전파(01+01, 0F+01, FF+01 등), 캐리 주입, 감산(5-3, 5-5) 점검";
static const char help_24[] PROGMEM = "      op           : OP 핀 식별용 (A=F0, B=CC 로 연산별 결과 패턴이 구분되는지 확인)";
static const char help_25[] PROGMEM = "      예) :alu walk 100 carry   -> 캐리 벡터를 settle 100ms 로 실행";

static const char help_30[] PROGMEM = "  :alu vec <A> <B> <CI> <FC> <IC> <SG> <op> [settle_ms] [hold]";
static const char help_31[] PROGMEM = "      벡터 1개를 직접 실행한다. 배선/극성 점검에 사용.";
static const char help_32[] PROGMEM = "      A, B        : 0~255 (0x.. 가능)";
static const char help_33[] PROGMEM = "      CI          : Carry-in 제어 (0/1)";
static const char help_34[] PROGMEM = "      FC          : From Flag Carry (0/1)  - 실제 캐리 = (CI ^ FC) | IC";
static const char help_35[] PROGMEM = "      IC          : Invert Carry (0/1)";
static const char help_36[] PROGMEM = "      SG          : Sign, 1 이면 B 를 반전(감산: A + ~B + 캐리)";
static const char help_37[] PROGMEM = "      op          : arith | xor | or | and | not";
static const char help_38[] PROGMEM = "      예) :alu vec 0x05 0x03 1 0 0 1 arith   -> 5 - 3 = 02 기대";
static const char help_39[] PROGMEM = "      hold : 1회 측정 후 핀 구동을 그대로 유지 (배선 점검용, 순서 무관). 해제는 :alu stop";
static const char help_39b[] PROGMEM = "      예) :alu vec 0x10 0x00 0 0 0 0 arith hold   -> 결과 핀을 확인하며 배선 점검";
static const char help_39c[] PROGMEM = "  :alu stop";
static const char help_39d[] PROGMEM = "      hold 로 유지 중인 ALU 신호를 풀고 전 핀을 릴레이 OFF 로 되돌린다.";

static const char help_40[] PROGMEM = "  :alu inv [name 0|1]";
static const char help_41[] PROGMEM = "      신호별 논리 반전 설정 (배선/접점 NO·NC 극성 점검용). 인자 없으면 현재 설정 출력.";
static const char help_42[] PROGMEM = "      구동 신호: a b ci fc ic sg op   |  읽기 신호: res sign carry zero";
static const char help_43[] PROGMEM = "      all = 구동 신호 전체,  rd = 읽기 신호 전체";
static const char help_44[] PROGMEM = "      예) :alu inv carry 1   -> Carry 읽기 극성 반전";

static const char help_50[] PROGMEM = "  :alu pins";
static const char help_51[] PROGMEM = "      ALU 핀 배정표 출력 (신호 -> 아두이노 핀 번호).";
static const char help_52[] PROGMEM = "  :alu limit [n]";
static const char help_53[] PROGMEM = "      동시 ON 릴레이 채널 수 제한을 확인/변경 (0~30, 0 = 제한 없음, 기본 7 = 500mA 예산).";
static const char help_54[] PROGMEM = "      어댑터 용량을 올리면 값을 키우고, 재업로드 없이 바로 적용된다. 예) :alu limit 12";

static const char help_60[] PROGMEM = "[레지스터 테스트]";
static const char help_61[] PROGMEM = "  :register [bits] [count] [settle_ms]";
static const char help_62[] PROGMEM = "      레지스터에 값을 쓰고 다시 읽어 비교한다.";
static const char help_63[] PROGMEM = "      bits 기본 4 (1~8), count 기본 10 (1~65535), settle_ms 기본 50 (0~60000)";
static const char help_64[] PROGMEM = "      예) :register 8 20   -> 8비트, 20회";
static const char help_65[] PROGMEM = "  :register pins";
static const char help_66[] PROGMEM = "      레지스터 핀 배정표 출력 (Data D54~D61, Read D62, Write D63).";

static const char help_67[] PROGMEM = "[메모리 흉내 모드]";
static const char help_68[] PROGMEM = "  :mem [init] [user] [settle_ms]";
static const char help_68b[] PROGMEM = "      프로그램 256x16 / 데이터 256x8 메모리를 아두이노가 흉내 낸다. 실행 중 다른 기능은 막힌다.";
static const char help_68c[] PROGMEM = "      init : 두 영역을 랜덤값으로 재생성   user : mem_user.h 의 배열을 적재 (나머지 0)";
static const char help_68d[] PROGMEM = "      settle_ms : 0~60000, 기본 50. 주소/제어 변화 후 판정까지 대기 시간";
static const char help_68e[] PROGMEM = "      인자 없으면 기존 내용 유지 (전원 후 최초는 0). 예) :mem user 100";
static const char help_68f[] PROGMEM = "  :mem stop";
static const char help_68g[] PROGMEM = "      메모리 모드 종료, 메모리 핀 해제.";
static const char help_68h[] PROGMEM = "  :mem pins";
static const char help_68i[] PROGMEM = "      메모리 핀 맵 출력.";

static const char help_70[] PROGMEM = "[기타]";
static const char help_71[] PROGMEM = "  :pinstate";
static const char help_72[] PROGMEM = "      모든 제어/데이터 핀의 현재 레벨을 MSB 부터 출력 (x = 미사용 핀).";
static const char help_73[] PROGMEM = "      테스트 전 유휴(모든 릴레이 OFF) 상태 확인용.";
static const char help_74[] PROGMEM = "  :abort";
static const char help_75[] PROGMEM = "      실행 중인 테스트를 즉시 중단하고 구동 핀을 안전 상태(릴레이 OFF)로 되돌린다.";
static const char help_76[] PROGMEM = "  :help";
static const char help_77[] PROGMEM = "      이 도움말을 출력한다.";
static const char help_78[] PROGMEM = "  :decoder / :logicblock";
static const char help_79[] PROGMEM = "      아직 구현되지 않음 (자리만 확보).";

static const char *const help_lines[] PROGMEM = {
  help_00, help_01, help_02, help_03, help_04,
  help_10, help_11, help_12, help_13, help_14, help_15, help_16, help_17, help_18,
  help_20, help_21, help_22, help_23, help_24, help_25,
  help_30, help_31, help_32, help_33, help_34, help_35, help_36, help_37, help_38, help_39, help_39b, help_39c, help_39d,
  help_40, help_41, help_42, help_43, help_44,
  help_50, help_51, help_52, help_53, help_54,
  help_60, help_61, help_62, help_63, help_64, help_65, help_66,
  help_67, help_68, help_68b, help_68c, help_68d, help_68e, help_68f, help_68g, help_68h, help_68i,
  help_70, help_71, help_72, help_73, help_74, help_75, help_76, help_77, help_78, help_79,
};
#define HELP_LINE_COUNT (sizeof(help_lines) / sizeof(help_lines[0]))

static void print_help(void)
{
  char buf[HELP_LINE_MAX];
  for (uint8_t i = 0; i < HELP_LINE_COUNT; i++) {
    strncpy_P(buf, (const char *)pgm_read_ptr(&help_lines[i]), sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    sp_Print(buf);
    sp_Print("\r\n");
  }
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
    else if (mem_IsActive()) { mem_Stop(); alu_Init(); register_Init(); sp_Print("mem stopped\r\n"); }
    else sp_Print("nothing running\r\n");
    return;
  }

  /* :mem 실행 중에는 메모리가 자원을 모두 쓰므로 다른 명령을 막는다 */
  if (mem_IsActive() && strcmp(argv[0], ":mem") != 0 && strcmp(argv[0], ":help") != 0) {
    sp_Print("ERR: mem mode is running (use :mem stop or :abort first)\r\n");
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
