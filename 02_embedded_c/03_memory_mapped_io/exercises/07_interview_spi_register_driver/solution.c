/*
 * Solution 07 - Write a polled SPI driver from its register description
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void spi_enable(spi_regs_t *s) { mmio_write(&s->CR1, mmio_read(&s->CR1) | SPI_CR1_SPE); }

static bool wait_flag(spi_regs_t *s, uint32_t mask, bool want_set, uint32_t max_polls) {
    for (uint32_t i = 0; i < max_polls; i++) {
        bool is_set = (mmio_read(&s->SR) & mask) != 0u;
        if (is_set == want_set) {
            return true;
        }
    }
    return false;
}

bool spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t n, uint32_t max_polls) {
    for (size_t i = 0; i < n; i++) {
        if (!wait_flag(s, SPI_SR_TXE, true, max_polls)) {
            return false;
        }
        mmio_write(&s->DR, tx != NULL ? tx[i] : 0xFFu);
        if (!wait_flag(s, SPI_SR_RXNE, true, max_polls)) {
            return false;
        }
        uint8_t in = (uint8_t)(mmio_read(&s->DR) & 0xFFu); /* always read: clears RXNE */
        if (rx != NULL) {
            rx[i] = in;
        }
    }
    return wait_flag(s, SPI_SR_BSY, false, max_polls);
}

/* ============ CHECKS (same as exercise.c) ============ */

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
