#ifndef UART_BAUD_API_H
#define UART_BAUD_API_H
#include <stdbool.h>
#include <stdint.h>
bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm);
#endif
