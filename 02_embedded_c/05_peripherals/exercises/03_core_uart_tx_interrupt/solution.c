#include "api.h"

void uart_tx_init(uart_tx_t *u, uart_regs_t *regs) {
    u->regs = regs;
    u->head = 0;
    u->tail = 0;
}

size_t uart_write(uart_tx_t *u, const uint8_t *data, size_t n) {
    uint32_t head = u->head;
    uint32_t free_slots = UART_TXBUF - (head - u->tail);
    size_t count = n < free_slots ? n : free_slots;
    for (size_t i = 0; i < count; i++) {
        u->buf[(head + i) % UART_TXBUF] = data[i];
    }
    u->head = head + (uint32_t)count; /* publish before enabling the interrupt */
    if (count > 0u) {
        uint32_t saved = irq_save(); /* CR1 RMW races with the ISR clearing TXEIE */
        mmio_write(&u->regs->CR1, mmio_read(&u->regs->CR1) | UART_CR1_TXEIE);
        irq_restore(saved);
    }
    return count;
}

void uart_tx_isr(uart_tx_t *u) {
    if (!(mmio_read(&u->regs->SR) & UART_SR_TXE)) {
        return;
    }
    uint32_t tail = u->tail;
    if (tail == u->head) {
        /* Nothing left: stop the interrupt, or TXE (always set when idle) fires forever. */
        mmio_write(&u->regs->CR1, mmio_read(&u->regs->CR1) & ~UART_CR1_TXEIE);
        return;
    }
    mmio_write(&u->regs->DR, u->buf[tail % UART_TXBUF]);
    u->tail = tail + 1u;
}
