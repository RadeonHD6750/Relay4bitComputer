#include <stdio.h>
#include "register_report.h"
#include "register_pins.h"
#include "serial_port.h"

static void bin_str(char *dst, uint8_t bits, uint8_t v)   /* MSB 먼저, bits 자리 */
{
  for (uint8_t i = 0; i < bits; i++)
    dst[i] = ((v >> (bits - 1 - i)) & 1u) ? '1' : '0';
  dst[bits] = '\0';
}

void register_report_Pins(void)
{
  sp_Print("Register pin map (Arduino Mega 2560)\r\n");
  sp_Printf("  Data[N-1:0] : D%d..D%d (bit0..bit7 중 하위 N개)  양방향\r\n",
            REG_PIN_DATA_BASE, REG_PIN_DATA_BASE + 7);
  sp_Printf("  Read        : D%d  OUT\r\n", REG_PIN_READ);
  sp_Printf("  Write       : D%d  OUT\r\n", REG_PIN_WRITE);
}

void register_report_Begin(uint8_t bits, uint16_t count, uint16_t settle_ms)
{
  sp_Printf("\r\n:register %u %u %u  (write %ums -> idle %ums -> read %ums)\r\n",
            (unsigned)bits, (unsigned)count, (unsigned)settle_ms,
            (unsigned)settle_ms, (unsigned)settle_ms, (unsigned)settle_ms);
  sp_Print(" #    | WRITE        | READ         | RES\r\n");
  sp_Print("------+--------------+--------------+----------------\r\n");
}

uint8_t register_report_Row(uint16_t idx, uint8_t bits, uint8_t wr, uint8_t rd)
{
  char wb[9], rb[9];
  uint8_t mask = (uint8_t)((1u << bits) - 1u);
  uint8_t diff = (uint8_t)((wr ^ rd) & mask);

  bin_str(wb, bits, wr);
  bin_str(rb, bits, rd);

  if (diff == 0) {
    sp_Printf("%-5u | 0x%02X %-8s | 0x%02X %-8s | PASS\r\n",
              (unsigned)idx, (unsigned)wr, wb, (unsigned)rd, rb);
    return 1;
  }
  sp_Printf("%-5u | 0x%02X %-8s | 0x%02X %-8s | FAIL (xor 0x%02X)\r\n",
            (unsigned)idx, (unsigned)wr, wb, (unsigned)rd, rb, (unsigned)diff);
  return 0;
}

void register_report_Summary(uint16_t total, uint16_t pass, uint16_t fail, uint8_t aborted)
{
  sp_Printf("SUMMARY: %u tests, %u PASS, %u FAIL%s\r\n",
            (unsigned)total, (unsigned)pass, (unsigned)fail,
            aborted ? "  (ABORTED)" : "");
}
