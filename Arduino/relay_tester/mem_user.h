#ifndef MEM_USER_H
#define MEM_USER_H

/*
 * 사용자 메모리 초기값 — `:mem user` 명령으로 적재된다.
 *
 *  - 프로그램 메모리: 워드 16bit. MEM_USER_PROG[주소] 가 주소 0x00~0xFF 의 값.
 *  - 데이터 메모리  : 워드 8bit.  MEM_USER_DATA[주소] 가 주소 0x00~0xFF 의 값.
 *  - 배열은 256 칸 이하로 쓴다. 적은 칸은 나머지 주소가 0 으로 채워진다.
 *  - 256 칸을 넘으면 컴파일 오류가 난다.
 *
 * 작성 예)
 *   MEM_USER_PROG = { 0x1234, 0x00FF }   -> 주소 0x00 = 0x1234, 0x01 = 0x00FF
 *   MEM_USER_DATA = { 0x05 }             -> 주소 0x00 = 0x05
 */

#include <avr/pgmspace.h>
#include <stdint.h>

static const uint16_t MEM_USER_PROG[] PROGMEM = {
  0x0000,   /* 0x00 */
};

static const uint8_t MEM_USER_DATA[] PROGMEM = {
  0x00,     /* 0x00 */
};

#endif
