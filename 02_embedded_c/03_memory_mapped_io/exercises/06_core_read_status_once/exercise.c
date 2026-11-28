#include "api.h"

int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats) {
    /* TODO: this version rereads SR for every decision and never clears errors */
    if (mmio_read(&u->SR) & UART_SR_ORE) {
        stats->overruns++;
    }
    if (mmio_read(&u->SR) & (UART_SR_FE | UART_SR_NE)) {
        return -2;
    }
    if (mmio_read(&u->SR) & UART_SR_RXNE) {
        return (int)(mmio_read(&u->DR) & 0xFFu);
    }
    return -1;
}
