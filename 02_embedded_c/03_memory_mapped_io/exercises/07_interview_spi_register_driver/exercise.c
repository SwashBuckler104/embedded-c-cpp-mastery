/*
 * Exercise 07 - interview (30-40 min) - Write a polled SPI driver from its register description
 *
 * "Here's the register description of an SPI peripheral. Write a full-duplex transfer
 * function." It's a classic interview task, because it shows whether you respect status flags,
 * bound every wait, and know that SPI receives a byte for every byte it sends.
 *
 *      CR1 (rw)  bit 6  SPE   peripheral enable
 *      SR  (r)   bit 0  RXNE  a received byte is in DR (cleared by reading DR)
 *                bit 1  TXE   DR can accept the next byte (cleared by writing DR)
 *                bit 7  BSY   a transfer is in progress
 *      DR  (rw)  write: byte to send; read: byte received
 *
 *     void spi_enable(spi_regs_t *s);   // set SPE without disturbing other CR1 bits
 *
 *     // Full duplex: send n bytes from tx (0xFF for each byte if tx is NULL), store the n received
 *     // bytes in rx (discard them if rx is NULL). Every wait is bounded by max_polls reads of SR.
 *     // Returns false on a timeout (the transfer is abandoned). Waits for BSY to clear at the end.
 *     bool spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t n,
 *                       uint32_t max_polls);
 *
 * RULES
 *   - Write DR only when TXE is set, and read DR only when RXNE is set. The simulated peripheral
 *     in the checks record any violation.
 *   - Read DR once per byte, even when rx is NULL, or RXNE stays set and the next byte overruns.
 *   - Use only mmio_read/mmio_write.
 *
 *   Expected complexity: O(n) bus transfers.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t SR;
    volatile uint32_t DR;
} spi_regs_t;
#define SPI_CR1_SPE (1u << 6)
#define SPI_SR_RXNE (1u << 0)
#define SPI_SR_TXE (1u << 1)
#define SPI_SR_BSY (1u << 7)
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);

/* ===================== YOUR CODE ===================== */

void spi_enable(spi_regs_t *s) {
    /* TODO */
    (void)s;
}

bool spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t n, uint32_t max_polls) {
    /* TODO */
    (void)s;
    (void)tx;
    (void)rx;
    (void)n;
    (void)max_polls;
    return false;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* --- simulated SPI peripheral with a device that answers tx ^ 0x5A ------- */
static spi_regs_t g_spi;
static unsigned g_polls_until_done; /* SR reads until the current byte completes */
static unsigned g_latency;          /* configured latency per byte */
static int g_stalled;               /* device never finishes */
static unsigned g_violations, g_dr_writes, g_dr_reads, g_cr1_writes;
static uint8_t g_shift;

static void sim_reset(unsigned latency) {
    memset((void *)&g_spi, 0, sizeof g_spi);
    g_spi.SR = SPI_SR_TXE;
    g_latency = latency;
    g_polls_until_done = 0;
    g_stalled = 0;
    g_violations = g_dr_writes = g_dr_reads = g_cr1_writes = 0;
}

uint32_t mmio_read(const volatile uint32_t *reg) {
    if (reg == &g_spi.SR) {
        if ((g_spi.SR & SPI_SR_BSY) && !g_stalled) {
            if (g_polls_until_done == 0) {
                g_spi.SR &= ~SPI_SR_BSY;
                g_spi.SR |= SPI_SR_RXNE | SPI_SR_TXE;
                g_spi.DR = (uint32_t)(g_shift ^ 0x5Au);
            } else {
                g_polls_until_done--;
            }
        }
        return g_spi.SR;
    }
    if (reg == &g_spi.DR) {
        g_dr_reads++;
        if (!(g_spi.SR & SPI_SR_RXNE)) {
            g_violations++; /* reading DR with nothing received */
        }
        g_spi.SR &= ~SPI_SR_RXNE;
        return g_spi.DR;
    }
    return *reg;
}

void mmio_write(volatile uint32_t *reg, uint32_t value) {
    if (reg == &g_spi.DR) {
        g_dr_writes++;
        if (!(g_spi.SR & SPI_SR_TXE) || (g_spi.SR & SPI_SR_RXNE)) {
            g_violations++; /* not ready, or the previous byte wasn't read (overrun) */
        }
        g_shift = (uint8_t)value;
        g_spi.SR &= ~SPI_SR_TXE;
        g_spi.SR |= SPI_SR_BSY;
        g_polls_until_done = g_latency;
        return;
    }
    if (reg == &g_spi.CR1) {
        g_cr1_writes++;
    }
    *reg = value;
}

static void test_enable_preserves_other_bits(void) {
    sim_reset(0);
    g_spi.CR1 = 0x0305u;
    spi_enable(&g_spi);
    check_eq((uintmax_t)g_spi.CR1, (uintmax_t)(0x0305u | SPI_CR1_SPE), __LINE__);
    check_eq((uintmax_t)g_cr1_writes, 1, __LINE__);
}

static void test_full_duplex_transfer(void) {
    sim_reset(3);
    const uint8_t tx[4] = {0x00, 0x5A, 0xFF, 0x12};
    uint8_t rx[4] = {0};
    check(spi_transfer(&g_spi, tx, rx, 4, 100), __LINE__);
    check_eq((uintmax_t)rx[0], 0x5A, __LINE__);
    check_eq((uintmax_t)rx[1], 0x00, __LINE__);
    check_eq((uintmax_t)rx[2], 0xA5, __LINE__);
    check_eq((uintmax_t)rx[3], 0x48, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
    check_eq((uintmax_t)g_dr_writes, 4, __LINE__);
    check_eq((uintmax_t)g_dr_reads, 4, __LINE__);
}

static void test_null_buffers(void) {
    sim_reset(1);
    uint8_t rx[3] = {0};
    check(spi_transfer(&g_spi, NULL, rx, 3, 100), __LINE__); /* sends 0xFF */
    check_eq((uintmax_t)rx[0], 0xA5, __LINE__);
    const uint8_t tx[2] = {1, 2};
    check(spi_transfer(&g_spi, tx, NULL, 2, 100), __LINE__); /* must still read each byte */
    check_eq((uintmax_t)g_dr_reads, 5, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
}

static void test_timeout_when_the_device_stalls(void) {
    sim_reset(2);
    g_stalled = 1;
    const uint8_t tx[2] = {1, 2};
    uint8_t rx[2];
    check(!spi_transfer(&g_spi, tx, rx, 2, 50), __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
}

static void test_zero_length_is_a_no_op(void) {
    sim_reset(0);
    check(spi_transfer(&g_spi, NULL, NULL, 0, 10), __LINE__);
    check_eq((uintmax_t)g_dr_writes, 0, __LINE__);
}

int main(void) {
    run("enable preserves other bits", test_enable_preserves_other_bits);
    run("full duplex transfer", test_full_duplex_transfer);
    run("null buffers", test_null_buffers);
    run("timeout when the device stalls", test_timeout_when_the_device_stalls);
    run("zero length is a no op", test_zero_length_is_a_no_op);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Write a helper static bool wait_flag(spi_regs_t *s, uint32_t mask, bool set, uint32_t
 *    max_polls) that polls SR up to max_polls times.
 *
 * 2. Per byte: wait TXE, write DR, wait RXNE, read DR. After the loop, wait for BSY to clear.
 *
 * 3. spi_enable is a read-modify-write of CR1: read it once, OR in SPE, and write it once.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why must the driver read every received byte, even when it only wants to send?
 *   - How would you speed this up? (Write the next byte as soon as TXE rises; then DMA.)
 *   - What changes if this runs with interrupts, or with an RTOS?
 */
