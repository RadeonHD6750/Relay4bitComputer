#ifndef ALU_GPIO_H
#define ALU_GPIO_H
#include "alu_model.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t ALU_PIN_A[8];
extern const uint8_t ALU_PIN_B[8];
extern const uint8_t ALU_PIN_RES[8];

/* 사용 가능한 신호 (ALU_UNUSED_PIN_LIST 에 없는 핀) 를 비트마스크로 표현 */
typedef struct {
  uint8_t a_mask, b_mask, res_mask;   /* bit i = 해당 비트 핀 사용 */
  uint8_t ctrl_mask;                  /* bit0 CarryIn, bit1 FromFlag, bit2 Invert, bit3 Sign */
  uint8_t op_mask;                    /* bit i = alu_op_t i 사용 */
  uint8_t flag_mask;                  /* bit0 Sign, bit1 Carry, bit2 Zero */
} alu_caps_t;

void                alu_gpio_Init(void);                    /* 사용 핀만 모드 설정, 입력 LOW */
void                alu_gpio_Drive(const alu_input_t *in);  /* 사용하는 입력/제어/OP 핀 구동 */
void                alu_gpio_Sample(alu_output_t *out);     /* 사용하는 결과/플래그 핀 읽기 */
void                alu_gpio_Safe(void);                    /* 모든 구동 핀 LOW */
const alu_caps_t   *alu_gpio_Caps(void);

/* 신호별 논리 반전 (배선/접점(NO/NC) 극성 점검용, 런타임 변경)
 * 이름: a b ci fc ic sg op (구동) / res sign carry zero (읽기).  반환 0 = OK, -1 = 이름 오류 */
int                 alu_gpio_SetInvert(const char *name, uint8_t value);
void                alu_gpio_PrintInvert(void);
uint8_t             alu_gpio_PinUnused(uint8_t pin);       /* ALU_UNUSED_PIN_LIST 에 있는가 */
uint8_t             alu_gpio_DrvActive(uint8_t pin);       /* 이 구동 핀에서 릴레이 ON 이 되는 레벨 (HIGH/LOW) */
/* 이 입력 벡터를 구동할 때 ON(통전) 되는 릴레이 채널 수 (반전 설정 반영, 미사용 핀 제외) */
uint8_t             alu_gpio_CountOn(const alu_input_t *in);

#ifdef __cplusplus
}
#endif
#endif
