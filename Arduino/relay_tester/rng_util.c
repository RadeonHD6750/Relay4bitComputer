#include <Arduino.h>
#include <stdlib.h>
#include "rng_util.h"
#include "alu_pins.h"

void rng_Init(void)
{
  static uint8_t inited = 0;
  if (inited) return;
  inited = 1;
  uint32_t seed = micros();
  for (uint8_t i = 0; i < 16; i++) {
    seed = (seed << 3) ^ (uint32_t)analogRead(RNG_SEED_PIN) ^ micros();
  }
  srandom(seed);
}

uint8_t rng_Bits(uint8_t nbits)
{
  if (nbits == 0) return 0;
  if (nbits > 8) nbits = 8;
  return (uint8_t)((uint8_t)random() & (uint8_t)((1u << nbits) - 1u));
}

uint8_t rng_Range(uint8_t n)
{
  return n ? (uint8_t)(random() % n) : 0;
}
