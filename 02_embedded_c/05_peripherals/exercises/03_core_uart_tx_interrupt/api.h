#ifndef UART_TX_API_H
#define UART_TX_API_H
#include <stddef.h>
#include <stdint.h>
#define UART_TXBUF 16u
#define UART_SR_TXE (1u << 7)
#define UART_CR1_TXEIE (1u << 7)
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t CR1;
} uart_regs_t;
typedef struct {
    uart_regs_t *regs;
    uint8_t buf[UART_TXBUF];
    volatile uint32_t head; /* written by uart_write only */
    volatile uint32_t tail; /* written by the ISR only */
} uart_tx_t;
/* Provided by the test. */
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);
uint32_t irq_save(void);
void irq_restore(uint32_t saved);

void uart_tx_init(uart_tx_t *u, uart_regs_t *regs);
size_t uart_write(uart_tx_t *u, const uint8_t *data, size_t n);
void uart_tx_isr(uart_tx_t *u);
#endif
