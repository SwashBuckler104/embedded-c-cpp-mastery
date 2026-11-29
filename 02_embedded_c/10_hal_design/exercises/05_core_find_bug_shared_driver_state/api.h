#ifndef SHARED_STATE_API_H
#define SHARED_STATE_API_H
#include <stdint.h>

typedef void (*uart_rx_cb_t)(void *ctx, uint8_t byte);

typedef struct {
    uint32_t base;
    uart_rx_cb_t rx_cb;
    void *rx_ctx;
    uint32_t rx_count;
} uart_t;

void uart_init(uart_t *u, uint32_t base);
void uart_set_rx_callback(uart_t *u, uart_rx_cb_t cb, void *ctx);
void uart_rx_irq(uart_t *u, uint8_t byte);
uint32_t uart_rx_count(const uart_t *u);
#endif
