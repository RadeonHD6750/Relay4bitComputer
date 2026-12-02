#ifndef TEST_CONFIG_H
#define TEST_CONFIG_H

/* 공통 설정 */
#define UART_BAUD               115200UL
#define UART_LINE_MAX           64      /* 명령 한 줄 최대 길이 */
#define CMD_ARGV_MAX            6       /* 토큰 최대 개수(명령 포함) */

/* 출력 핀 논리 극성: HIGH 가 논리 1 이면 HIGH, 반전이면 LOW */
#define OUT_ACTIVE_LEVEL        HIGH
/* 출력 핀 모드: 외부 풀다운이면 INPUT, 반전 + 풀업이면 INPUT_PULLUP */
#define OUT_PIN_MODE            INPUT

#endif
