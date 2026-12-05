#include <Arduino.h>
#include "register_gpio.h"
#include "register_pins.h"
#include "gpio_util.h"
#include "test_config.h"

const uint8_t REG_PIN_DATA[8] = {
  REG_PIN_DATA_BASE+0, REG_PIN_DATA_BASE+1, REG_PIN_DATA_BASE+2, REG_PIN_DATA_BASE+3,
  REG_PIN_DATA_BASE+4, REG_PIN_DATA_BASE+5, REG_PIN_DATA_BASE+6, REG_PIN_DATA_BASE+7 };

/* 버스 해제: AVR 은 INPUT 상태에서 PORT=1 이면 풀업이 켜지므로, LOW 로 내린 뒤 입력 전환 */
static void release_bus(uint8_t bits)
{
  gpio_WriteBus(REG_PIN_DATA, bits, 0);
  gpio_ModeBus(REG_PIN_DATA, bits, OUT_PIN_MODE);
}

void register_gpio_Init(void)
{
  pinMode(REG_PIN_READ,  OUTPUT);
  pinMode(REG_PIN_WRITE, OUTPUT);
  register_gpio_Safe(REG_DATA_BITS_MAX);
}

void register_gpio_BeginWrite(uint8_t bits, uint8_t value)
{
  gpio_WriteBus(REG_PIN_DATA, bits, 0);                /* 전환 순간 글리치 방지 */
  gpio_ModeBus(REG_PIN_DATA, bits, OUTPUT);
  gpio_WriteBus(REG_PIN_DATA, bits, value);            /* 데이터 먼저 */
  digitalWrite(REG_PIN_WRITE, HIGH);                   /* 그 다음 Write=1 */
}

void register_gpio_EndWrite(uint8_t bits)
{
  digitalWrite(REG_PIN_WRITE, LOW);                    /* Write 먼저 내리고 */
  release_bus(bits);                                   /* 그 다음 버스 해제(유휴) */
}

void register_gpio_BeginRead(void)  { digitalWrite(REG_PIN_READ, HIGH); }
void register_gpio_EndRead(void)    { digitalWrite(REG_PIN_READ, LOW);  }

uint8_t register_gpio_Sample(uint8_t bits)
{
  return gpio_ReadBus(REG_PIN_DATA, bits, OUT_ACTIVE_LEVEL);
}

void register_gpio_Safe(uint8_t bits)
{
  digitalWrite(REG_PIN_READ,  LOW);
  digitalWrite(REG_PIN_WRITE, LOW);
  release_bus(bits);
}
