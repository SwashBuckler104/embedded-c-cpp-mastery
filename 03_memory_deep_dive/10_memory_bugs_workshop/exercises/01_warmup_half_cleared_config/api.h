#ifndef HALF_CLEARED_API_H
#define HALF_CLEARED_API_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t baud;
    uint8_t parity, stop_bits, flow_control;
    char name[16];
    uint32_t timeout_ms;
} uart_cfg_t;

void uart_cfg_reset(uart_cfg_t *cfg);
void mem_zero(void *p, size_t n);
#endif
