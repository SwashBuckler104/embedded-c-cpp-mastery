#include "api.h"
#include "task.h"

void periodic_task(void *pv) {
    periodic_cfg_t *cfg = pv;
    for (uint32_t c = 0; c < cfg->cycles; c++) {
        cfg->wake[c] = xTaskGetTickCount();
        (void)cfg->work(c);
        vTaskDelay(cfg->period); /* TODO: drifts, and misses are never counted */
    }
    cfg->done = true;
    vTaskSuspend(NULL);
}
