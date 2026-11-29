#include <stddef.h>

#include "api.h"

static uart_rx_cb_t s_rx_cb;
static void *s_rx_ctx;
static uint32_t s_rx_count;

void uart_init(uart_t *u, uint32_t base) {
    u->base = base;
    u->rx_cb = NULL;
    u->rx_ctx = NULL;
    u->rx_count = 0;
    /* (on target: clock enable, baud, RXNE interrupt enable for this base) */
}

void uart_set_rx_callback(uart_t *u, uart_rx_cb_t cb, void *ctx) {
    (void)u;
    s_rx_cb = cb;
    s_rx_ctx = ctx;
}

void uart_rx_irq(uart_t *u, uint8_t byte) {
    (void)u;
    s_rx_count++;
    if (s_rx_cb != NULL) {
        s_rx_cb(s_rx_ctx, byte);
    }
}

uint32_t uart_rx_count(const uart_t *u) {
    (void)u;
    return s_rx_count;
}
