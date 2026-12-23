#include <string.h>
#include <avr/pgmspace.h>
#include "mem_store.h"
#include "mem_user.h"
#include "rng_util.h"

uint16_t mem_prog[MEM_PROG_WORDS];
uint8_t  mem_data[MEM_DATA_WORDS];

#define MEM_USER_PROG_LEN  (sizeof(MEM_USER_PROG) / sizeof(MEM_USER_PROG[0]))
#define MEM_USER_DATA_LEN  (sizeof(MEM_USER_DATA) / sizeof(MEM_USER_DATA[0]))

/* 배열이 저장소 크기를 넘으면 컴파일 오류 (음수 배열 크기) */
typedef char mem_user_prog_fits[(MEM_USER_PROG_LEN <= MEM_PROG_WORDS) ? 1 : -1];
typedef char mem_user_data_fits[(MEM_USER_DATA_LEN <= MEM_DATA_WORDS) ? 1 : -1];

void mem_store_Zero(void)
{
  memset(mem_prog, 0, sizeof(mem_prog));
  memset(mem_data, 0, sizeof(mem_data));
}

void mem_store_Random(void)
{
  rng_Init();
  for (uint16_t i = 0; i < MEM_PROG_WORDS; i++) {
    mem_prog[i] = ((uint16_t)rng_Bits(8) << 8) | rng_Bits(8);
  }
  for (uint16_t i = 0; i < MEM_DATA_WORDS; i++) {
    mem_data[i] = rng_Bits(8);
  }
}

void mem_store_LoadUser(void)
{
  for (uint16_t i = 0; i < MEM_PROG_WORDS; i++) {
    mem_prog[i] = (i < MEM_USER_PROG_LEN) ? pgm_read_word(&MEM_USER_PROG[i]) : 0;
  }
  for (uint16_t i = 0; i < MEM_DATA_WORDS; i++) {
    mem_data[i] = (i < MEM_USER_DATA_LEN) ? pgm_read_byte(&MEM_USER_DATA[i]) : 0;
  }
}
