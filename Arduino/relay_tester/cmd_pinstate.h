#ifndef CMD_PINSTATE_H
#define CMD_PINSTATE_H

#ifdef __cplusplus
extern "C" {
#endif

/* :pinstate — 모든 ALU/Register 핀의 현재 레벨을 출력 (유휴 상태 점검용) */
int cmd_pinstate_Handler(int argc, char **argv);

#ifdef __cplusplus
}
#endif
#endif
