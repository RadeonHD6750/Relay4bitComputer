#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>
#include "serial_port.h"

extern "C" {

void sp_Init(unsigned long baud) { Serial.begin(baud); }
int  sp_Available(void)          { return Serial.available(); }
int  sp_Read(void)               { return Serial.read(); }
void sp_Print(const char *s)     { Serial.print(s); }

void sp_Printf(const char *fmt, ...)
{
  char buf[160];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.print(buf);
}

}
