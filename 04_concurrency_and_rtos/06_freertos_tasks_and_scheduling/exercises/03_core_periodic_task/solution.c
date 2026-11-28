#include "api.h"
#include "task.h"

void periodic_task(void *pv) {
    periodic_cfg_t *cfg = pv;
    TickType_t last_wake = xTaskGetTickCount(); /* the grid's origin, set once */
    for (uint32_t c = 0; c < cfg->cycles; c++) {
        cfg->wake[c] = xTaskGetTickCount();
        (void)cfg->work(c);
        /* Absolute wake-up on the grid; pdFALSE = the deadline had already passed. */
        if (xTaskDelayUntil(&last_wake, cfg->period) == pdFALSE) {
            cfg->misses++;
        }
    }
    cfg->done = true;
    vTaskSuspend(NULL);
}
