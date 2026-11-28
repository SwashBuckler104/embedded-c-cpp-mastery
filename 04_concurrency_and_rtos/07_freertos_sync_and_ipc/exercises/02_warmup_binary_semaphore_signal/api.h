#ifndef BIN_SEM_API_H
#define BIN_SEM_API_H
#include <stdbool.h>

#include "FreeRTOS.h"
void signal_init(void);
void button_isr(void);
bool wait_for_button(TickType_t timeout);
#endif
