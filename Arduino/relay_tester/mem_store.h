#ifndef MEM_STORE_H
#define MEM_STORE_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MEM_PROG_WORDS   256    /* 프로그램: 16bit x 256 */
#define MEM_DATA_WORDS   256    /* 데이터  : 8bit  x 256 */

extern uint16_t mem_prog[MEM_PROG_WORDS];
extern uint8_t  mem_data[MEM_DATA_WORDS];

void mem_store_Zero(void);       /* 전부 0 */
void mem_store_Random(void);     /* :mem init — 랜덤 재생성 */
void mem_store_LoadUser(void);   /* :mem user — mem_user.h 배열 적재 (나머지 0) */

#ifdef __cplusplus
}
#endif
#endif
