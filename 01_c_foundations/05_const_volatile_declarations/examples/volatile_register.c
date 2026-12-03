/*
 * volatile_register.c - volatile makes every read and write of a register really happen
 *
 * volatile tells the compiler that every access to an object is an
 * observable side effect: each read must really load from memory, and each
 * write must really store, in program order relative to other volatile
 * accesses. That is exactly what a memory-mapped hardware register needs.
 *
 * On a PC we can't touch real peripheral addresses, so the "peripheral" here
 * is a static struct. In firmware the pointer comes from the datasheet:
 *     #define UART1 ((uart_regs_t *)0x40011000u)
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g volatile_register.c -o volatile_register && ./volatile_register
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    volatile uint32_t SR;  /* 0x00 status: the hardware sets bits here */
    volatile uint32_t DR;  /* 0x04 data */
    volatile uint32_t BRR; /* 0x08 baud rate */
    volatile uint32_t CR1; /* 0x0C control */
} uart_regs_t;

/* The layout must match the datasheet exactly. Check it at compile time. */
_Static_assert(offsetof(uart_regs_t, DR) == 0x04, "DR offset");
_Static_assert(offsetof(uart_regs_t, CR1) == 0x0C, "CR1 offset");
_Static_assert(sizeof(uart_regs_t) == 0x10, "register block size");

#define UART_SR_TXE (1u << 7)
#define UART_CR1_UE (1u << 13)
#define UART_CR1_TE (1u << 3)

static uart_regs_t s_fake_uart1; /* stands in for the peripheral */

/* A read-only status register seen through const volatile:
 *   volatile         every read really happens (the hardware may change it)
 *   const            this code may not write it
 *   the final const  the pointer itself is fixed */
static const volatile uint32_t *const UART1_SR = &s_fake_uart1.SR;

static void uart_enable(uart_regs_t *u) {
    u->CR1 = UART_CR1_UE | UART_CR1_TE; /* one volatile store */
}

static uint32_t polls_until_txe(uint32_t max_polls) {
    uint32_t n = 0;
    /* Without volatile, the optimiser could load SR once and loop forever. */
    while ((*UART1_SR & UART_SR_TXE) == 0u && n < max_polls) {
        n++;
        if (n == 3) {
            s_fake_uart1.SR |= UART_SR_TXE; /* pretend the hardware sets TXE now */
        }
    }
    return n;
}

int main(void) {
    printf("--- 1. A register block as a struct of volatile members ---\n");
    uart_enable(&s_fake_uart1);
    printf("CR1 = 0x%04X   (UE bit 13 | TE bit 3)\n", (unsigned)s_fake_uart1.CR1);

    printf("\n--- 2. Polling a status bit ---\n");
    printf("TXE was seen after %u polls   (every poll really read SR)\n",
           (unsigned)polls_until_txe(100));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A register block as a struct of volatile members ---
 *   CR1 = 0x2008   (UE bit 13 | TE bit 3)
 *
 *   --- 2. Polling a status bit ---
 *   TXE was seen after 3 polls   (every poll really read SR)
 */
