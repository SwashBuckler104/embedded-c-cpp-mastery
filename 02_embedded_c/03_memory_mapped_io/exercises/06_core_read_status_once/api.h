#ifndef UART_STATUS_API_H
#define UART_STATUS_API_H
#include <stdint.h>
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
} uart_regs_t;
#define UART_SR_FE (1u << 1)
#define UART_SR_NE (1u << 2)
#define UART_SR_ORE (1u << 3)
#define UART_SR_RXNE (1u << 5)
typedef struct {
    uint32_t overruns, framing, noise;
} uart_stats_t;
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);
int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats);
#endif
