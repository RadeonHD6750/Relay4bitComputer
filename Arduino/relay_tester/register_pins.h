#ifndef REGISTER_PINS_H
#define REGISTER_PINS_H

/*
 * Register 테스트 핀 배정 — Arduino Mega 2560  (핀 번호는 이 파일에서만 정의)
 *
 *  신호            핀                              방향
 *  --------------  ------------------------------  ----------------------------------
 *  Data[N-1:0]     D54..D61  (A0..A7, bit0..bit7)  양방향 (Write 구간: OUT, 그 외: IN)
 *  Read            D62       (A8)                  OUT   1 이면 레지스터가 Data 버스에 값을 출력
 *  Write           D63       (A9)                  OUT   1 이면 기존 값 삭제 후 Data 로 덮어씀
 *
 *  - Data 읽기 구간(IN)은 포토커플러(PC817) 출력 -> INPUT_PULLUP, LOW = 논리 1 (test_config.h)
 *    Data 쓰기 구간(OUT)은 반전 없음: 논리 1 = HIGH
 *  - Data 는 최대 8핀 중 하위 N핀만 사용(워드폭 N = 1..8, 기본 4)
 *  - 아날로그 핀(A0~A9)을 디지털 번호(54~63)로 사용
 */

#define REG_DATA_BITS_MAX   8
#define REG_PIN_DATA_BASE   54   /* D54..D61 */
#define REG_PIN_READ        62
#define REG_PIN_WRITE       63

#endif
