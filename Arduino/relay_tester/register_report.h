#ifndef REGISTER_REPORT_H
#define REGISTER_REPORT_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void    register_report_Pins(void);
void    register_report_Begin(uint8_t bits, uint16_t count, uint16_t settle_ms);
/* 반환: 1 = PASS, 0 = FAIL */
uint8_t register_report_Row(uint16_t idx, uint8_t bits, uint8_t wr, uint8_t rd);
void    register_report_Summary(uint16_t total, uint16_t pass, uint16_t fail, uint8_t aborted);

#ifdef __cplusplus
}
#endif
#endif
