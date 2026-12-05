#ifndef REGISTER_GPIO_H
#define REGISTER_GPIO_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t REG_PIN_DATA[8];

void    register_gpio_Init(void);
void    register_gpio_BeginWrite(uint8_t bits, uint8_t value);  /* Data 구동 후 Write=1 */
void    register_gpio_EndWrite(uint8_t bits);                   /* Write=0 후 Data 버스 해제 */
void    register_gpio_BeginRead(void);                          /* Read=1 (Data 는 입력 상태) */
uint8_t register_gpio_Sample(uint8_t bits);                     /* Data 읽기 */
void    register_gpio_EndRead(void);                            /* Read=0 */
void    register_gpio_Safe(uint8_t bits);                       /* 모든 구동 해제 */

#ifdef __cplusplus
}
#endif
#endif
