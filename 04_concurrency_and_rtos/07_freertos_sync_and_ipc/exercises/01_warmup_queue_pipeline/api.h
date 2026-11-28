#ifndef PIPELINE_API_H
#define PIPELINE_API_H
#include <stdbool.h>

#include "FreeRTOS.h"
#include "queue.h"
#define PIPE_DEPTH 4
bool pipeline_create(void);
QueueHandle_t pipeline_input(void);
QueueHandle_t pipeline_output(void);
#endif
