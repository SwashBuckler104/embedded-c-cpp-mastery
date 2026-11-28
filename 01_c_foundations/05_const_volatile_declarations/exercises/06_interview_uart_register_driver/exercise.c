#include "api.h"

bool uart_init(uart_regs_t *u, uint32_t pclk_hz, uint32_t baud) {
    /* TODO */
    (void)u;
    (void)pclk_hz;
    (void)baud;
    return false;
}

bool uart_putc(uart_regs_t *u, uint8_t c, uint32_t max_polls, void (*tick)(void)) {
    /* TODO */
    (void)u;
    (void)c;
    (void)max_polls;
    (void)tick;
    return false;
}

int uart_getc(uart_regs_t *u) {
    /* TODO */
    (void)u;
    return -1;
}
