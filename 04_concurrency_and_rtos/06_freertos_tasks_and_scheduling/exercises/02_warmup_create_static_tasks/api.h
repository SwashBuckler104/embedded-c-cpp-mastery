#ifndef STATIC_TASKS_API_H
#define STATIC_TASKS_API_H
#include <stdint.h>
#define NUM_WORKERS 3
#define ITERATIONS 100
int create_workers(void);
extern volatile uint32_t g_total;
extern volatile uint32_t g_finished;
#endif
