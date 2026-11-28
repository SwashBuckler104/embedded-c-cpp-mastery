#include "api.h"

static TaskHandle_t s_handler;

void encoder_init(TaskHandle_t handler) { s_handler = handler; }

void encoder_isr(void) {
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(s_handler, &woken); /* increments the task's notification value */
    portYIELD_FROM_ISR(woken);
}

uint32_t encoder_take_edges(TickType_t timeout) {
    /* pdTRUE: return the whole count and clear it, so one wake-up handles a burst */
    return (uint32_t)ulTaskNotifyTake(pdTRUE, timeout);
}
