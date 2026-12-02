#ifndef CMD_DISPATCH_H
#define CMD_DISPATCH_H

#ifdef __cplusplus
extern "C" {
#endif

/* 한 줄(":alu 8 10" 등)을 토큰으로 나눠 해당 명령 핸들러를 호출. line 은 수정됨 */
void cmd_Dispatch(char *line);

#ifdef __cplusplus
}
#endif
#endif
