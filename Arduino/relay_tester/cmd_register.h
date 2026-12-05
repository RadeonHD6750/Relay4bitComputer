#ifndef CMD_REGISTER_H
#define CMD_REGISTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* :register [bits=4] [count=10] [settle_ms=50]   |   :register pins */
int cmd_register_Handler(int argc, char **argv);

#ifdef __cplusplus
}
#endif
#endif
