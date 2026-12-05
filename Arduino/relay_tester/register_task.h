#ifndef REGISTER_TASK_H
#define REGISTER_TASK_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REG_DEFAULT_BITS       4
#define REG_DEFAULT_COUNT      10
#define REG_SETTLE_MS_DEFAULT  50

void    register_Init(void);
void    register_Task(void);            /* loop() 에서 반복 호출 (논블로킹) */

/* 반환: 0 = 시작됨, -1 = 이미 진행 중 */
int     register_Request(uint8_t bits, uint16_t count, uint16_t settle_ms);
void    register_Abort(void);
uint8_t register_IsBusy(void);

#ifdef __cplusplus
}
#endif
#endif
