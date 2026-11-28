#ifndef PERIODIC_API_H
#define PERIODIC_API_H
#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
typedef struct {
    TickType_t period;
    uint32_t cycles;
    TickType_t (*work)(uint32_t cycle);
    TickType_t wake[32];
    uint32_t misses;
    volatile bool done;
} periodic_cfg_t;
void periodic_task(void *pv);
#endif
