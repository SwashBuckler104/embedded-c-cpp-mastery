/*
 * vector_table.c - the Cortex-M vector table: an array of handler addresses
 *
 * The table holds the initial stack pointer, then one handler address per
 * exception number.
 *
 *   exception number:  0     1      2    3          ... 11   14     15       16+n
 *   meaning:           MSP   Reset  NMI  HardFault  ... SVC  PendSV SysTick  IRQn
 *
 * CMSIS numbers device interrupts from 0 (IRQn), so exception = IRQn + 16,
 * and the system exceptions have negative IRQn (SysTick_IRQn = -1).
 * On reset the core reads word 0 into MSP and word 1 into PC. On an
 * interrupt it stacks r0-r3, r12, lr, pc, xPSR and loads PC from the table:
 * no software dispatch at all. Handlers are plain C functions.
 *
 * The bare-metal version is ../arm/irq_demo.c. Here the same table is an
 * ordinary array this program calls through, standing in for the hardware.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g vector_table.c -o vector_table && ./vector_table
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef void (*handler_t)(void);

static unsigned g_hits[64];
static void default_handler(void) { g_hits[0]++; } /* catch-all: unexpected IRQ */
static void systick_handler(void) { g_hits[15]++; }
static void usart1_handler(void) { g_hits[16 + 37]++; } /* USART1_IRQn = 37 on STM32F4 */

#define EXC_NUM(irqn) ((irqn) + 16)

static handler_t g_vectors[16 + 38];

static void build_table(void) {
    for (size_t i = 1; i < sizeof g_vectors / sizeof g_vectors[0]; i++) {
        g_vectors[i] = default_handler;
    }
    g_vectors[0] = NULL; /* on target: the initial stack pointer value */
    g_vectors[15] = systick_handler;
    g_vectors[EXC_NUM(37)] = usart1_handler;
}

/* What the hardware does when exception `n` is taken (minus the stacking). */
static void take_exception(unsigned n) { g_vectors[n](); }

int main(void) {
    build_table();
    take_exception(15);          /* SysTick */
    take_exception(EXC_NUM(37)); /* USART1 */
    take_exception(EXC_NUM(5));  /* an IRQ nobody installed a handler for */
    printf("SysTick handler ran %u time(s)    (exception 15)\n", g_hits[15]);
    printf("USART1 handler ran %u time(s)     (IRQn 37 = exception 53)\n", g_hits[16 + 37]);
    printf("default handler ran %u time(s)    (IRQn 5 had no handler)\n", g_hits[0]);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   SysTick handler ran 1 time(s)    (exception 15)
 *   USART1 handler ran 1 time(s)     (IRQn 37 = exception 53)
 *   default handler ran 1 time(s)    (IRQn 5 had no handler)
 */
