#include "api.h"

static TaskHandle_t s_handler;

void encoder_init(TaskHandle_t handler) { s_handler = handler; }

void encoder_isr(void) { /* TODO */ }

uint32_t encoder_take_edges(TickType_t timeout) {
    (void)timeout;
    return 0; /* TODO */
}
