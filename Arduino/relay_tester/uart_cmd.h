#ifndef UART_CMD_H
#define UART_CMD_H

#ifdef __cplusplus
extern "C" {
#endif

void uart_Init(void);
void uart_Task(void);     /* 한 줄이 완성되면 cmd_Dispatch() 호출 */

#ifdef __cplusplus
}
#endif
#endif
