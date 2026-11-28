#include "FreeRTOS.h"
#include "api.h"
#include "task.h"

volatile uint32_t g_total;
volatile uint32_t g_finished;

int create_workers(void) {
    return 0; /* TODO: create NUM_WORKERS static tasks */
}
