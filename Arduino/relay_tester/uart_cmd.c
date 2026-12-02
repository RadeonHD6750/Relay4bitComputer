#include <stdint.h>
#include "uart_cmd.h"
#include "cmd_dispatch.h"
#include "serial_port.h"
#include "test_config.h"

static char    line[UART_LINE_MAX];
static uint8_t len;
static uint8_t overflow;

void uart_Init(void)
{
  sp_Init(UART_BAUD);
  len = 0;
  overflow = 0;
  sp_Print("\r\nRelay computer tester ready. Type :help\r\n");
}

void uart_Task(void)
{
  while (sp_Available() > 0) {
    int c = sp_Read();
    if (c < 0) break;

    if (c == '\r' || c == '\n') {
      if (overflow) {
        sp_Print("ERR: line too long\r\n");
      } else if (len > 0) {
        line[len] = '\0';
        cmd_Dispatch(line);
      }
      len = 0;
      overflow = 0;
    } else if (c == 0x08 || c == 0x7F) {      /* backspace */
      if (len > 0) len--;
    } else if (len < UART_LINE_MAX - 1) {
      line[len++] = (char)c;
    } else {
      overflow = 1;
    }
  }
}
