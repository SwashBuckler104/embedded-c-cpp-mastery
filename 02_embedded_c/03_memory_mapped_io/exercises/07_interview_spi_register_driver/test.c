#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(enable_preserves_other_bits) {
    sim_reset(0);
    g_spi.CR1 = 0x0305u;
    spi_enable(&g_spi);
    CHECK_EQ(g_spi.CR1, 0x0305u | SPI_CR1_SPE);
    CHECK_EQ(g_cr1_writes, 1);
}

TEST(full_duplex_transfer) {
    sim_reset(3);
    const uint8_t tx[4] = {0x00, 0x5A, 0xFF, 0x12};
    uint8_t rx[4] = {0};
    CHECK(spi_transfer(&g_spi, tx, rx, 4, 100));
    CHECK_EQ(rx[0], 0x5A);
    CHECK_EQ(rx[1], 0x00);
    CHECK_EQ(rx[2], 0xA5);
    CHECK_EQ(rx[3], 0x48);
    CHECK_EQ(g_violations, 0);
    CHECK_EQ(g_dr_writes, 4);
    CHECK_EQ(g_dr_reads, 4);
}

TEST(null_buffers) {
    sim_reset(1);
    uint8_t rx[3] = {0};
    CHECK(spi_transfer(&g_spi, NULL, rx, 3, 100)); /* sends 0xFF */
    CHECK_EQ(rx[0], 0xA5);
    const uint8_t tx[2] = {1, 2};
    CHECK(spi_transfer(&g_spi, tx, NULL, 2, 100)); /* must still read each byte */
    CHECK_EQ(g_dr_reads, 5);
    CHECK_EQ(g_violations, 0);
}

TEST(timeout_when_the_device_stalls) {
    sim_reset(2);
    g_stalled = 1;
    const uint8_t tx[2] = {1, 2};
    uint8_t rx[2];
    CHECK(!spi_transfer(&g_spi, tx, rx, 2, 50));
    CHECK_EQ(g_violations, 0);
}

TEST(zero_length_is_a_no_op) {
    sim_reset(0);
    CHECK(spi_transfer(&g_spi, NULL, NULL, 0, 10));
    CHECK_EQ(g_dr_writes, 0);
}
