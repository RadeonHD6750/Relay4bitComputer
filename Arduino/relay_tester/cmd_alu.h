#ifndef CMD_ALU_H
#define CMD_ALU_H

#ifdef __cplusplus
extern "C" {
#endif

/* :alu <bits> <count> [settle_ms]   |   :alu pins */
int cmd_alu_Handler(int argc, char **argv);

#ifdef __cplusplus
}
#endif
#endif
