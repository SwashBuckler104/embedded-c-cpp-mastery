#include <stddef.h>

#include "api.h"

/* No file-scope state: everything that differs between instances lives in uart_t. */

void uart_init(uart_t *u, uint32_t base) {
    u->base = base;
    u->rx_cb = NULL;
    u->rx_ctx = NULL;
    u->rx_count = 0;
}

void uart_set_rx_callback(uart_t *u, uart_rx_cb_t cb, void *ctx) {
    /* On target, mask this UART's interrupt around the two writes so the ISR never sees a new
     * callback with the old context. */
    u->rx_cb = cb;
    u->rx_ctx = ctx;
}

void uart_rx_irq(uart_t *u, uint8_t byte) {
    u->rx_count++;
    if (u->rx_cb != NULL) {
        u->rx_cb(u->rx_ctx, byte);
    }
}

uint32_t uart_rx_count(const uart_t *u) { return u->rx_count; }
