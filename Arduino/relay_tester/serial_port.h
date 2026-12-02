#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

/* Arduino Serial(C++) 을 C 코드에서 쓰기 위한 얇은 래퍼. 구현: serial_port.cpp */
#ifdef __cplusplus
extern "C" {
#endif

void sp_Init(unsigned long baud);
int  sp_Available(void);
int  sp_Read(void);                     /* 없으면 -1 */
void sp_Print(const char *s);
void sp_Printf(const char *fmt, ...);   /* %f 미지원(AVR) */

#ifdef __cplusplus
}
#endif
#endif
