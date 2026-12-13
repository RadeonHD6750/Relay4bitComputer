#ifndef ALU_PINS_H
#define ALU_PINS_H

/*
 * ALU 테스트 핀 배정 — Arduino Mega 2560  (핀 번호는 이 파일에서만 정의)
 *
 *  방향은 아두이노 기준.  OUT = 아두이노가 ALU 로 구동,  IN = ALU 출력을 읽음
 *
 *  신호              핀 (bit0 → bit7)        방향
 *  ----------------  ----------------------  ----
 *  A[7:0]            D22 D23 D24 D25 D26 D27 D28 D29   OUT
 *  B[7:0]            D30 D31 D32 D33 D34 D35 D36 D37   OUT
 *  Carry-in          D38                      OUT
 *  From Flag Carry   D39                      OUT
 *  Invert Carry      D40                      OUT
 *  Sign (B 반전)     D41                      OUT
 *  OP Arithmetic     D5                       OUT   (연산자 선택: 상호배타, 동시에 1개만 HIGH)
 *  OP XOR            D6                       OUT
 *  OP OR             D7                       OUT
 *  OP AND            D8                       OUT
 *  OP NOT            D9                       OUT
 *  RESULT[7:0]       D42 D43 D44 D45 D46 D47 D48 D49   IN
 *  Flag Sign         D2                       IN
 *  Flag Carry        D3                       IN
 *  Flag Zero         D4                       IN
 *  (난수 시드용)     A15 — 미연결로 둘 것
 *
 *  IN 핀(RESULT, Flag)은 포토커플러(PC817) 출력 -> INPUT_PULLUP, LOW = 논리 1 (test_config.h)
 *
 *  사용하지 않는 핀: D0/D1(USB 시리얼), D13(LED), D14~D19(Serial1~3),
 *                    D20/D21(I2C), D50~D53(SPI) — 추후 확장용으로 비워 둠
 */

#define ALU_DATA_BITS      8

#define ALU_PIN_A_BASE     22   /* D22..D29 */
#define ALU_PIN_B_BASE     30   /* D30..D37 */
#define ALU_PIN_CARRY_IN   38
#define ALU_PIN_FROM_FLAG  39
#define ALU_PIN_INV_CARRY  40
#define ALU_PIN_SIGN       41
#define ALU_PIN_OP_ARITH   5
#define ALU_PIN_OP_XOR     6
#define ALU_PIN_OP_OR      7
#define ALU_PIN_OP_AND     8
#define ALU_PIN_OP_NOT     9
#define ALU_PIN_RES_BASE   42   /* D42..D49 */
#define ALU_PIN_FLAG_SIGN  2
#define ALU_PIN_FLAG_CARRY 3
#define ALU_PIN_FLAG_ZERO  4

#define RNG_SEED_PIN       A15

#endif
