#ifndef TEST_CONFIG_H
#define TEST_CONFIG_H

/* 공통 설정 */
#define UART_BAUD               115200UL
#define UART_LINE_MAX           64      /* 명령 한 줄 최대 길이 */
#define CMD_ARGV_MAX            12      /* 토큰 최대 개수(명령 포함) — :alu vec 이 10개 */

/*
 * 입력 핀(ALU RESULT / Flag, Register Data 읽기) 해석 설정
 *
 * 릴레이 출력은 PC817 포토커플러 모듈(점퍼 쇼트)을 거쳐 아두이노로 들어온다.
 *   - 릴레이 OFF : 포토커플러 OFF -> 출력 오픈드레인 -> 풀업에 의해 HIGH
 *   - 릴레이 ON  : 포토커플러 ON  -> 출력이 GND 로 떨어짐 -> LOW
 *   => 아두이노 입력은 INPUT_PULLUP 으로 설정하고, LOW 를 논리 1 로 해석(반전)한다.
 *
 * (구동용 출력 핀 — A/B/제어/OP/Read/Write/Data 쓰기 — 은 반전 없이 HIGH = 논리 1)
 */
#define OUT_ACTIVE_LEVEL        LOW           /* 이 레벨일 때 논리 1 */
#define OUT_PIN_MODE            INPUT_PULLUP  /* 입력 핀 모드 */

/*
 * 구동용 출력 핀(A, B, 제어, OP, Read, Write, Data 쓰기) 극성 — 릴레이 모듈(Arduino -> 릴레이) 입력 기준
 *
 *   DRV_ACTIVE_LEVEL = 릴레이가 ON(논리 1, LED 점등)이 되는 핀 레벨
 *     LOW  : Low-level trigger 모듈 (LOW 에서 릴레이 ON / LED 켜짐, HIGH 에서 OFF)   <- 현재 설정
 *     HIGH : High-level trigger 모듈
 *   유휴/종료/중단 시에는 항상 반대 레벨(= 릴레이 OFF, LED 꺼짐)로 구동한다.
 */
#ifndef DRV_ACTIVE_LEVEL
#define DRV_ACTIVE_LEVEL        LOW
#endif
#define DRV_IDLE_LEVEL          ((DRV_ACTIVE_LEVEL) == HIGH ? LOW : HIGH)

/*
 * ALU OP 핀 중 ARITH / XOR / OR / AND 는 Active HIGH 모듈 채널 (HIGH 에서 릴레이 ON).
 * NOT 은 DRV_ACTIVE_LEVEL 을 따른다.
 */
#define OP_ACTIVE_LEVEL         LOW

/*
 * 동시 ON(코일 통전) 채널 수 제한의 기본값 — 런타임에 `:alu limit <n>` 으로 변경 (재업로드 불필요)
 *   예산 500mA / 코일 1개 약 70mA  ->  7 (7 x 70mA = 490mA)
 *   0 = 제한 없음 (어댑터 용량이 충분할 때)
 */
#define COIL_LIMIT_DEFAULT      7

#endif
