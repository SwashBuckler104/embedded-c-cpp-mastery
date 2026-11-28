#ifndef UART_READ_API_H
#define UART_READ_API_H
#include <stddef.h>
#include <stdint.h>
/* Simulated hardware, provided by the test. */
size_t fifo_level(void);
uint8_t fifo_pop(void);
size_t uart_read(uint8_t *dst, size_t max);
#endif
