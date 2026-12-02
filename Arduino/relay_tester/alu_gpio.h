#ifndef ALU_GPIO_H
#define ALU_GPIO_H
#include "alu_model.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t ALU_PIN_A[8];
extern const uint8_t ALU_PIN_B[8];
extern const uint8_t ALU_PIN_RES[8];

void alu_gpio_Init(void);                       /* 핀 모드 설정, 입력 LOW */
void alu_gpio_Drive(const alu_input_t *in);     /* 입력/제어 핀 출력 */
void alu_gpio_Sample(alu_output_t *out);        /* 결과/플래그 핀 읽기 */
void alu_gpio_Safe(void);                       /* 모든 구동 핀 LOW */

#ifdef __cplusplus
}
#endif
#endif
