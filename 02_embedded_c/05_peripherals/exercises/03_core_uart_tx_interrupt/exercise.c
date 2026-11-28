#include "api.h"

void uart_tx_init(uart_tx_t *u, uart_regs_t *regs) {
    u->regs = regs;
    u->head = 0;
    u->tail = 0;
}

size_t uart_write(uart_tx_t *u, const uint8_t *data, size_t n) {
    /* TODO: this polls the hardware instead of queueing */
    for (size_t i = 0; i < n; i++) {
        mmio_write(&u->regs->DR, data[i]);
    }
    return n;
}

void uart_tx_isr(uart_tx_t *u) {
    /* TODO */
    (void)u;
}
