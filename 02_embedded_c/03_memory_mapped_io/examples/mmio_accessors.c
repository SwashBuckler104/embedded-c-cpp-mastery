/*
 * mmio_accessors.c - testing a driver on a PC by routing register access through two functions
 *
 * Real registers have side effects that RAM doesn't: reading a data register
 * pops a FIFO, writing 1 to a status bit clears it, writing BSRR changes
 * ODR. If the driver accesses registers through two tiny functions,
 *
 *     uint32_t mmio_read(const volatile uint32_t *reg);
 *     void     mmio_write(volatile uint32_t *reg, uint32_t value);
 *
 * then on target they are static inline one-instruction loads and stores,
 * and in a host test they are hooks that count accesses and simulate the
 * hardware. Exercises 03, 06 and 07 use this pattern.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g mmio_accessors.c -o mmio_accessors && ./mmio_accessors
 */
#include <stdint.h>
#include <stdio.h>

/* A write-1-to-clear status register (like many interrupt flag registers). */
typedef struct {
    volatile uint32_t ISR; /* flags, read-only */
    volatile uint32_t ICR; /* write 1 to clear the matching ISR flag */
} irq_regs_t;

static irq_regs_t g_dev;
static unsigned g_reads, g_writes;

/* Host-side hooks: count, and model the W1C behaviour of ICR. */
static uint32_t mmio_read(const volatile uint32_t *reg) {
    g_reads++;
    return *reg;
}
static void mmio_write(volatile uint32_t *reg, uint32_t value) {
    g_writes++;
    if (reg == &g_dev.ICR) {
        g_dev.ISR &= ~value; /* hardware behaviour: 1 bits clear flags */
        return;
    }
    *reg = value;
}

/* The driver under test: handle and acknowledge exactly what it saw. */
static uint32_t service_irq(irq_regs_t *d) {
    uint32_t pending = mmio_read(&d->ISR); /* read once */
    mmio_write(&d->ICR, pending);         /* clear only what we'll handle */
    return pending;
}

int main(void) {
    printf("--- 1. The driver against simulated hardware ---\n");
    g_dev.ISR = 0x5u; /* two flags pending */
    g_reads = g_writes = 0;
    uint32_t handled = service_irq(&g_dev);
    printf("service_irq handled 0x%X; ISR is now 0x%X; %u read, %u write\n", (unsigned)handled,
           (unsigned)g_dev.ISR, g_reads, g_writes);

    printf("\n--- 2. A flag that arrives after the read is not lost ---\n");
    g_dev.ISR = 0x1u;
    uint32_t seen = mmio_read(&g_dev.ISR);
    g_dev.ISR |= 0x8u;            /* the "hardware" raises another flag */
    mmio_write(&g_dev.ICR, seen); /* clears only what was seen */
    printf("ISR = 0x%X   (flag 0x8 survives, to be handled next time)\n", (unsigned)g_dev.ISR);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The driver against simulated hardware ---
 *   service_irq handled 0x5; ISR is now 0x0; 1 read, 1 write
 *
 *   --- 2. A flag that arrives after the read is not lost ---
 *   ISR = 0x8   (flag 0x8 survives, to be handled next time)
 */
