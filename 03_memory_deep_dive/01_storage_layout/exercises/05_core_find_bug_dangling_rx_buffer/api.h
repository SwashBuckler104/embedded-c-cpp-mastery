#ifndef DANGLING_RX_API_H
#define DANGLING_RX_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
bool app_request_reading(void);
void uart_rx_complete_isr(const uint8_t *incoming, size_t n);
bool app_poll_reading(uint16_t *out);
#endif
