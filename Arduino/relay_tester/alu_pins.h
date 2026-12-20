#ifndef ALU_PINS_H
#define ALU_PINS_H

/*
 * ALU 테스트 핀 배정 — Arduino Mega 2560  (핀 번호는 이 파일에서만 정의)
 *
 * Mega 의 D22~D53 은 2열 헤더(짝수 열 / 홀수 열)이므로, 버스 하나를 한 열에 배치한다.
 *
 *   짝수 열 : 22 24 26 28 30 32 34 36 | 38 40 42 44 46 48 50 52
 *               A[0..7]               |   RESULT[0..7] (IN)
 *   홀수 열 : 23 25 27 29 31 33 35 37 | 39 41 43 45 | 47 49 51 53
 *               B[0..7]               |  제어 4개    | OP 4개 (ARITH/XOR/OR/AND)
 *   D2~D5   : Flag Sign / Carry / Zero (IN),  OP NOT
 *
 *  신호              핀 (bit0 → bit7)                        방향
 *  ----------------  --------------------------------------  ----
 *  A[7:0]            D22 D24 D26 D28 D30 D32 D34 D36          OUT
 *  B[7:0]            D23 D25 D27 D29 D31 D33 D35 D37          OUT
 *  RESULT[7:0]       D38 D40 D42 D44 D46 D48 D50 D52          IN
 *  Invert Carry      D39                                      OUT
 *  Carry-in          D41                                      OUT
 *  From Flag Carry   D43                                      OUT
 *  Sign (B 반전)     D45                                      OUT
 *  OP Arithmetic     D47                                      OUT  (연산자 5개: one-hot, 상호배타)
 *  OP XOR            D49                                      OUT
 *  OP OR              D51                                      OUT
 *  OP AND             D53                                      OUT
 *  OP NOT            D5                                       OUT  (홀수 열이 가득 차 D5 로 배정)
 *  Flag Sign         D2                                       IN
 *  Flag Carry        D3                                       IN
 *  Flag Zero         D4                                       IN
 *  (난수 시드용)     A15 — 미연결로 둘 것
 *
 *  IN 핀(RESULT, Flag)은 포토커플러(PC817) 출력 -> INPUT_PULLUP, LOW = 논리 1 (test_config.h)
 *
 *  사용하지 않는 핀: D0/D1(USB 시리얼), D13(LED), D14~D19(Serial1~3),
 *                    D20/D21(I2C), D6~D12(예비)
 *  Register 는 register_pins.h (A0~A9 = D54~D63) 사용
 */

#define ALU_DATA_BITS      8
#define ALU_PIN_STRIDE     2    /* 같은 열에서 다음 핀까지의 간격 */

#define ALU_PIN_A_BASE     22   /* 22,24,...,36 */
#define ALU_PIN_B_BASE     23   /* 23,25,...,37 */
#define ALU_PIN_RES_BASE   38   /* 38,40,...,52 */
#define ALU_PIN_INV_CARRY  39
#define ALU_PIN_CARRY_IN   41
#define ALU_PIN_FROM_FLAG  43
#define ALU_PIN_SIGN       45
#define ALU_PIN_OP_ARITH   47
#define ALU_PIN_OP_XOR     49
#define ALU_PIN_OP_OR      51
#define ALU_PIN_OP_AND     53
#define ALU_PIN_OP_NOT     5
#define ALU_PIN_FLAG_SIGN  2
#define ALU_PIN_FLAG_CARRY 3
#define ALU_PIN_FLAG_ZERO  4

#define RNG_SEED_PIN       A15

/*
 * 사용 안 하는 핀 목록 (PIN_NONE 센티널은 코드가 자동으로 붙인다)
 *   - 각 핀 번호(또는 위 매크로) 뒤에 쉼표를 붙여서 나열한다. 비워 두면 전부 사용.
 *   - 목록에 있는 핀은 pinMode/구동/읽기를 하지 않는다.
 *   - 출력(구동) 핀   : 0 으로 취급 (A/B 해당 비트는 항상 0, 제어 핀은 0)
 *   - 입력(읽기) 핀   : don't care (RESULT 해당 비트 / Flag 는 비교 제외, 표에 '-')
 *   - OP 핀           : 해당 연산은 테스트에서 제외, 지정하면 에러
 *   예) #define ALU_UNUSED_PIN_LIST  ALU_PIN_OP_NOT, ALU_PIN_FLAG_ZERO,
 */
#ifndef PIN_NONE
#define PIN_NONE           0xFF
#endif

#ifndef ALU_UNUSED_PIN_LIST
#define ALU_UNUSED_PIN_LIST  ALU_PIN_OP_NOT,
#endif

#endif
