#ifndef TEST_CONFIG_H
#define TEST_CONFIG_H

/* 공통 설정 */
#define UART_BAUD               115200UL
#define UART_LINE_MAX           64      /* 명령 한 줄 최대 길이 */
#define CMD_ARGV_MAX            6       /* 토큰 최대 개수(명령 포함) */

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

#endif
