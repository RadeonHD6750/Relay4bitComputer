#ifndef RNG_UTIL_H
#define RNG_UTIL_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void     rng_Init(void);               /* 미연결 아날로그 핀 + micros 로 시드 */
uint8_t  rng_Bits(uint8_t nbits);      /* 하위 nbits 만 랜덤(0..8) */

#ifdef __cplusplus
}
#endif
#endif
