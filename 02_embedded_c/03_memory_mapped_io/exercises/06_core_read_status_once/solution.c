#include "api.h"

int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats) {
    uint32_t sr = mmio_read(&u->SR); /* one snapshot drives every decision */
    if ((sr & (UART_SR_RXNE | UART_SR_ORE | UART_SR_NE | UART_SR_FE)) == 0u) {
        return -1;
    }
    /* Reading DR after SR clears RXNE and completes the error-clear sequence. */
    uint8_t byte = (uint8_t)(mmio_read(&u->DR) & 0xFFu);
    if (sr & UART_SR_ORE) {
        stats->overruns++;
    }
    if (sr & UART_SR_FE) {
        stats->framing++;
    }
    if (sr & UART_SR_NE) {
        stats->noise++;
    }
    if (sr & (UART_SR_FE | UART_SR_NE)) {
        return -2;
    }
    return (sr & UART_SR_RXNE) ? (int)byte : -1;
}
