#ifndef GPIO_UTIL_H
#define GPIO_UTIL_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 핀 배열(pins[0] = bit0) 을 버스로 다루는 유틸 */
void    gpio_ModeBus(const uint8_t *pins, uint8_t n, uint8_t mode);
/* 구동 핀: 논리값(1 = 릴레이 ON) -> DRV_ACTIVE_LEVEL / DRV_IDLE_LEVEL 로 변환해서 출력 */
void    gpio_WritePin(uint8_t pin, uint8_t logic);
void    gpio_WriteIdle(uint8_t pin);                   /* 논리값과 무관하게 릴레이 OFF 레벨 */
void    gpio_WriteBus(const uint8_t *pins, uint8_t n, uint8_t value);
uint8_t gpio_ReadBus(const uint8_t *pins, uint8_t n, uint8_t active_level);

#ifdef __cplusplus
}
#endif
#endif
