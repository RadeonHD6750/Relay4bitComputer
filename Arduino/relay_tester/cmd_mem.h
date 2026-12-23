#ifndef CMD_MEM_H
#define CMD_MEM_H

#ifdef __cplusplus
extern "C" {
#endif

/* :mem [init] [user] [settle_ms]  |  :mem stop  |  :mem pins */
int cmd_mem_Handler(int argc, char **argv);

#ifdef __cplusplus
}
#endif
#endif
