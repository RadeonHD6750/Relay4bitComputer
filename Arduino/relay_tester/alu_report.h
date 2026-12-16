#ifndef ALU_REPORT_H
#define ALU_REPORT_H
#include "alu_model.h"
#include "alu_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

void alu_report_Pins(void);
void alu_report_Begin(uint8_t bits, uint16_t count, uint16_t settle_ms, int8_t op_filter,
                      const alu_caps_t *caps);
void alu_report_BeginVec(const char *title, uint16_t settle_ms, const alu_caps_t *caps);
/* 반환: 1 = PASS, 0 = FAIL */
uint8_t alu_report_Row(uint16_t idx, const alu_input_t *in,
                       const alu_output_t *exp, const alu_output_t *act,
                       const alu_caps_t *caps);
void alu_report_Summary(uint16_t total, uint16_t pass, uint16_t fail, uint8_t aborted);

#ifdef __cplusplus
}
#endif
#endif
