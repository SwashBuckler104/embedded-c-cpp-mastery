#include "api.h"

bool uart_init(uart_regs_t *u, uint32_t pclk_hz, uint32_t baud) {
    if (baud == 0u) {
        return false;
    }
    const uint64_t div = ((uint64_t)pclk_hz + baud / 2u) / baud;
    if (div == 0u || div > 0xFFFFu) {
        return false;
    }
    u->CR1 = 0u;               /* configure with the peripheral disabled */
    u->BRR = (uint32_t)div;
    u->CR1 = UART_CR1_UE | UART_CR1_TE | UART_CR1_RE;
    return true;
}

bool uart_putc(uart_regs_t *u, uint8_t c, uint32_t max_polls, void (*tick)(void)) {
    for (uint32_t i = 0; i < max_polls; i++) {
        if ((u->SR & UART_SR_TXE) != 0u) {
            u->DR = c;
            return true;
        }
        if (i + 1u < max_polls) {
            tick();
        }
    }
    return false;
}

int uart_getc(uart_regs_t *u) {
    const uint32_t sr = u->SR; /* one read; decide from the snapshot */
    if ((sr & UART_SR_ORE) != 0u) {
        (void)u->DR;           /* SR-then-DR read sequence clears the overrun */
        return -2;
    }
    if ((sr & UART_SR_RXNE) != 0u) {
        return (int)(u->DR & 0xFFu);
    }
    return -1;
}
