#ifndef NOTIFY_COUNT_API_H
#define NOTIFY_COUNT_API_H
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
void encoder_init(TaskHandle_t handler);
void encoder_isr(void);
uint32_t encoder_take_edges(TickType_t timeout);
#endif
