#include <Arduino.h>
#include "gpio_util.h"

void gpio_ModeBus(const uint8_t *pins, uint8_t n, uint8_t mode)
{
  for (uint8_t i = 0; i < n; i++) pinMode(pins[i], mode);
}

void gpio_WriteBus(const uint8_t *pins, uint8_t n, uint8_t value)
{
  for (uint8_t i = 0; i < n; i++)
    digitalWrite(pins[i], (value >> i) & 1u ? HIGH : LOW);
}

uint8_t gpio_ReadBus(const uint8_t *pins, uint8_t n, uint8_t active_level)
{
  uint8_t v = 0;
  for (uint8_t i = 0; i < n; i++)
    if (digitalRead(pins[i]) == active_level) v |= (uint8_t)(1u << i);
  return v;
}
