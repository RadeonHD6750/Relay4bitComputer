#ifndef ALU_TASK_H
#define ALU_TASK_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ALU_SETTLE_MS_DEFAULT  50

void    alu_Init(void);
void    alu_Task(void);                 /* loop() 에서 반복 호출 (논블로킹) */

/* op_filter: -1 = 5개 연산자 랜덤, 0..4 = alu_op_t 로 고정
 * 반환: 0 = 시작됨, -1 = 이미 진행 중 */
int     alu_Request(uint8_t bits, uint16_t count, uint16_t settle_ms, int8_t op_filter);
void    alu_Abort(void);
uint8_t alu_IsBusy(void);

#ifdef __cplusplus
}
#endif
#endif
