#include <stdbool.h>

#include "api.h"

/* The ISR does almost nothing, as it should: it saves the byte and flags the task. */
static volatile uint8_t s_latest;
static volatile bool s_pending;
static uint32_t s_overruns;

void uart_reset(void) {
    s_latest = 0;
    s_pending = false;
    s_overruns = 0;
}

void uart_rx_isr(uint8_t byte) {
    s_latest = byte;
    s_pending = true;
}

void uart_task_poll(void) {
    if (s_pending) {
        handle_byte(s_latest);
        s_pending = false;
    }
}

uint32_t uart_overruns(void) { return s_overruns; }
