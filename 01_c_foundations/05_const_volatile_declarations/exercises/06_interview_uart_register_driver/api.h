#ifndef UART_DRIVER_API_H
#define UART_DRIVER_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    volatile uint32_t SR;  /* 0x00 */
    volatile uint32_t DR;  /* 0x04 */
    volatile uint32_t BRR; /* 0x08 */
    volatile uint32_t CR1; /* 0x0C */
} uart_regs_t;

_Static_assert(offsetof(uart_regs_t, SR) == 0x00, "SR offset");
_Static_assert(offsetof(uart_regs_t, DR) == 0x04, "DR offset");
_Static_assert(offsetof(uart_regs_t, BRR) == 0x08, "BRR offset");
_Static_assert(offsetof(uart_regs_t, CR1) == 0x0C, "CR1 offset");

#define UART_SR_TXE (1u << 7)
#define UART_SR_RXNE (1u << 5)
#define UART_SR_ORE (1u << 3)
#define UART_CR1_UE (1u << 13)
#define UART_CR1_TE (1u << 3)
#define UART_CR1_RE (1u << 2)

bool uart_init(uart_regs_t *u, uint32_t pclk_hz, uint32_t baud);
bool uart_putc(uart_regs_t *u, uint8_t c, uint32_t max_polls, void (*tick)(void));
int uart_getc(uart_regs_t *u);
#endif
