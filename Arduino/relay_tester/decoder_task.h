#ifndef DECODER_TASK_H
#define DECODER_TASK_H

/* TODO: decoder 테스트 태스크 (미구현 — 자리만 확보)
 * 구현 후 relay_tester.ino 의 setup()/loop() 주석을 해제 */
#ifdef __cplusplus
extern "C" {
#endif

void decoder_Init(void);
void decoder_Task(void);

#ifdef __cplusplus
}
#endif
#endif
