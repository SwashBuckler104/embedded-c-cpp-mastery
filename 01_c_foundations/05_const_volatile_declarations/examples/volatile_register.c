/*
 * volatile_register.c - `volatile` tells the compiler that every access to the
 * object is an observable side effect: each read must really load from memory
 * and each write must really store, in program order relative to other
 * volatile accesses. That is exactly what a memory-mapped register needs.
 *
 * On the host we can't touch real peripheral addresses, so the "peripheral"
 * is a static struct. In firmware the pointer would come from the datasheet:
 *     #define UART1 ((uart_regs_t *)0x40011000u)
 */
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    volatile uint32_t SR;        /* 0x00 status (hardware sets bits)       */
    volatile uint32_t DR;        /* 0x04 data                              */
    volatile uint32_t BRR;       /* 0x08 baud rate                         */
    volatile uint32_t CR1;       /* 0x0C control                           */
} uart_regs_t;

/* The layout must match the datasheet exactly. Check it at compile time. */
_Static_assert(offsetof(uart_regs_t, DR) == 0x04, "DR offset");
_Static_assert(offsetof(uart_regs_t, CR1) == 0x0C, "CR1 offset");
_Static_assert(sizeof(uart_regs_t) == 0x10, "register block size");

#define UART_SR_TXE (1u << 7)
#define UART_CR1_UE (1u << 13)
#define UART_CR1_TE (1u << 3)

static uart_regs_t s_fake_uart1; /* stands in for the peripheral */

/* A read-only status register viewed through `const volatile`:
 *   volatile -> every read really happens (hardware may change it)
 *   const    -> this code may not write it
 *   the final const -> the pointer itself is fixed */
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
            s_fake_uart1.SR |= UART_SR_TXE; /* the "hardware" sets TXE */
        }
    }
    return n;
}

TEST(register_block_layout_and_access) {
    uart_enable(&s_fake_uart1);
    CHECK_EQ(s_fake_uart1.CR1, UART_CR1_UE | UART_CR1_TE);
    CHECK_EQ(polls_until_txe(100), 3);
}
