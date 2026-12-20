#ifndef ALU_TASK_H
#define ALU_TASK_H
#include <stdint.h>
#include "alu_model.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ALU_SETTLE_MS_DEFAULT  50

void    alu_Init(void);
void    alu_Task(void);                 /* loop() 에서 반복 호출 (논블로킹) */

/* op_filter: -1 = 사용 가능한 연산자 중 랜덤, 0..4 = alu_op_t 로 고정
 * 반환: 0 = 시작됨, -1 = 이미 진행 중, -2 = 지정한 연산자 핀이 사용 안 함,
 *       -3 = 사용 가능한 연산자가 하나도 없음 */
int     alu_Request(uint8_t bits, uint16_t count, uint16_t settle_ms, int8_t op_filter);
/* 지정 벡터 1개 실행 (디버깅용). hold=1 이면 1회 측정 후 핀 구동을 유지하고 alu_Stop() 까지 대기.
 * 반환: 0 = 시작됨, -1 = busy, -2 = 연산자 핀 미사용 */
int     alu_RequestVec(const alu_input_t *in, uint16_t settle_ms, uint8_t hold);
/* 고정 점검 벡터 세트 실행. set: 0 = base(걷는 1/제어/논리), 1 = carry(캐리 전파/감산), 2 = op(연산자 식별)
 * 반환: 0 = 시작됨, -1 = busy */
#define ALU_WALK_BASE   0
#define ALU_WALK_CARRY  1
#define ALU_WALK_OP     2
int     alu_RequestWalk(uint16_t settle_ms, uint8_t set);
void    alu_Abort(void);
/* 동시 ON 채널 수 제한 (전원 예산). 0 = 제한 없음 */
void    alu_SetCoilLimit(uint8_t n);
uint8_t alu_GetCoilLimit(void);       /* 0 = 제한 없음 */
int     alu_Stop(void);                 /* 유지 상태 해제. 반환: 0 = 해제됨, -1 = 유지 중 아님 */
uint8_t alu_IsHolding(void);
uint8_t alu_IsBusy(void);
uint8_t alu_OpUsable(uint8_t op);       /* 해당 연산자 핀이 사용 설정인가 */

#ifdef __cplusplus
}
#endif
#endif
