#ifndef GPIO_UTIL_H
#define GPIO_UTIL_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 핀 배열(pins[0] = bit0) 을 버스로 다루는 유틸 */
void    gpio_ModeBus(const uint8_t *pins, uint8_t n, uint8_t mode);
void    gpio_WriteBus(const uint8_t *pins, uint8_t n, uint8_t value);
uint8_t gpio_ReadBus(const uint8_t *pins, uint8_t n, uint8_t active_level);

#ifdef __cplusplus
}
#endif
#endif
