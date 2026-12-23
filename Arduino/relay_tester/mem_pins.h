#ifndef MEM_PINS_H
#define MEM_PINS_H

/*
 * :mem 메모리 흉내 모드 핀 맵 (유일 정의 위치). 번호가 낮은 핀 = LSB.
 * 배열 초기화식으로 쓰므로 mem_task.c 에서만 include 한다.
 */

/* 프로그램 메모리: 주소 8bit(입력), 데이터 16bit(읽기 시 출력) */
#define MEM_PA_PINS   { 22, 24, 26, 28, 30, 32, 34, 36 }
#define MEM_PD_PINS   { 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 43, 45, 47, 49, 51, 53 }

/* 데이터 메모리: 주소 8bit(입력), 데이터 8bit(읽기 출력 / 쓰기 입력) */
#define MEM_DA_PINS   { 14, 15, 16, 17, 18, 19, 20, 21 }
#define MEM_DD_PINS   { 38, 40, 42, 44, 46, 48, 50, 52 }

/* 제어선 (A8 부터 할당) */
#define MEM_PIN_PROG_READ   62   /* A8  */
#define MEM_PIN_PROG_EN     63   /* A9  */
#define MEM_PIN_DATA_READ   64   /* A10 */
#define MEM_PIN_DATA_WRITE  65   /* A11 */
#define MEM_PIN_DATA_EN     66   /* A12 */

/*
 * 제어선 활성 레벨 (계전기 컴퓨터 측 신호 기준). 임시 HIGH (설계 문서 M1 미확정).
 */
#define MEM_CTRL_ACTIVE_LEVEL   HIGH

#endif
