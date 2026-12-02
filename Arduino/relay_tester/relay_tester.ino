/*
 * Relay computer component tester — Arduino Mega 2560
 *   UART 명령: :alu  (:decoder / :logicblock / :register 는 추후)
 *   main 에서는 *_Task() 만 호출한다.
 */
#include "uart_cmd.h"
#include "alu_task.h"
// #include "decoder_task.h"
// #include "logicblock_task.h"
// #include "register_task.h"

void setup()
{
  uart_Init();
  alu_Init();
  // decoder_Init();
  // logicblock_Init();
  // register_Init();
}

void loop()
{
  uart_Task();
  alu_Task();
  // decoder_Task();
  // logicblock_Task();
  // register_Task();
}
