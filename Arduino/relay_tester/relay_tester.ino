/*
 * Relay computer component tester — Arduino Mega 2560
 *   UART 명령: :alu, :register  (:decoder / :logicblock 는 추후)
 *   main 에서는 *_Task() 만 호출한다.
 */
#include "uart_cmd.h"
#include "alu_task.h"
// #include "decoder_task.h"
// #include "logicblock_task.h"
#include "register_task.h"
#include "mem_task.h"

void setup()
{
  /* 구동 핀을 가장 먼저 LOW 로 만든다 (시리얼 초기화보다 앞) */
  alu_Init();
  register_Init();
  mem_Init();
  // decoder_Init();
  // logicblock_Init();
  uart_Init();
}

void loop()
{
  uart_Task();
  alu_Task();
  // decoder_Task();
  // logicblock_Task();
  register_Task();
  mem_Task();
}
