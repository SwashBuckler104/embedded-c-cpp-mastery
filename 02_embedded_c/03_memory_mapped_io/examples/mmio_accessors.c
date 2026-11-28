/*
 * mmio_accessors.c - how firmware drivers are unit-tested on a PC.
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
 */
#include <stdint.h>

#include "emb_test.h"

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

TEST(driver_logic_tested_against_simulated_hardware) {
    g_dev.ISR = 0x5u;
    g_reads = g_writes = 0;
    CHECK_EQ(service_irq(&g_dev), 0x5u);
    CHECK_EQ(g_dev.ISR, 0u);
    CHECK_EQ(g_reads, 1u);
    CHECK_EQ(g_writes, 1u);
    /* A flag arriving after the read is NOT cleared by mistake. */
    g_dev.ISR = 0x1u;
    uint32_t seen = mmio_read(&g_dev.ISR);
    g_dev.ISR |= 0x8u; /* "hardware" raises another flag */
    mmio_write(&g_dev.ICR, seen);
    CHECK_EQ(g_dev.ISR, 0x8u);
}
