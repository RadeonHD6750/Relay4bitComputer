#ifndef CMD_REGISTER_H
#define CMD_REGISTER_H

/* TODO: :register 명령 핸들러 (미구현 — 자리만 확보)
 * cmd_dispatch.c 의 cmd_table 에서 NULL 을 이 핸들러로 교체할 것 */
#ifdef __cplusplus
extern "C" {
#endif

int cmd_register_Handler(int argc, char **argv);

#ifdef __cplusplus
}
#endif
#endif
