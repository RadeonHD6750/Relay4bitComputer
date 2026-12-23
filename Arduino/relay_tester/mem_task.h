#ifndef MEM_TASK_H
#define MEM_TASK_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MEM_SETTLE_MS_DEFAULT  50

void    mem_Init(void);                  /* setup() — 저장소 0 초기화, 모드 꺼짐 */
void    mem_Task(void);                  /* loop() 에서 반복 호출 (논블로킹) */

/* 메모리 모드 시작/종료. 시작 전에 ALU/Register 가 실행 중이면 호출하지 말 것. */
void    mem_Start(uint16_t settle_ms);
void    mem_Stop(void);                  /* 메모리 핀 전부 해제 */
uint8_t mem_IsActive(void);

#ifdef __cplusplus
}
#endif
#endif
