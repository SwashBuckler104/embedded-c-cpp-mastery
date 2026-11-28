#include <string.h>

#include "api.h"
#include "emb_test.h"

/* --- simulated GPIO port -------------------------------------------------- */
static gpio_regs_t g_port;
static unsigned g_reads, g_writes, g_odr_writes, g_bsrr_writes;

uint32_t mmio_read(const volatile uint32_t *reg) {
    g_reads++;
    if (reg == &g_port.BSRR) {
        return 0; /* write-only: reads as zero */
    }
    return *reg;
}

void mmio_write(volatile uint32_t *reg, uint32_t value) {
    g_writes++;
    if (reg == &g_port.BSRR) {
        g_bsrr_writes++;
        uint32_t set = value & 0xFFFFu;
        uint32_t reset = value >> 16;
        g_port.ODR = (g_port.ODR & ~reset) | set; /* set wins when both are written */
        return;
    }
    if (reg == &g_port.ODR) {
        g_odr_writes++;
    }
    *reg = value;
}

static void reset_port(uint32_t odr) {
    memset((void *)&g_port, 0, sizeof g_port);
    g_port.ODR = odr;
    g_reads = g_writes = g_odr_writes = g_bsrr_writes = 0;
}

TEST(set_and_clear_are_single_blind_writes) {
    reset_port(0x00F0u);
    gpio_set(&g_port, 0x0003u);
    CHECK_EQ(g_port.ODR, 0x00F3u);
    gpio_clear(&g_port, 0x0030u);
    CHECK_EQ(g_port.ODR, 0x00C3u);
    CHECK_EQ(g_reads, 0);
    CHECK_EQ(g_bsrr_writes, 2);
    CHECK_EQ(g_odr_writes, 0);
}

TEST(masked_write_changes_only_masked_pins) {
    reset_port(0xA5A5u);
    gpio_write_masked(&g_port, 0x00FFu, 0x1234u); /* low byte becomes 0x34 */
    CHECK_EQ(g_port.ODR, 0xA534u);
    CHECK_EQ(g_reads, 0);
    CHECK_EQ(g_writes, 1);
    CHECK_EQ(g_odr_writes, 0);
}

TEST(toggle_reads_once_writes_once) {
    reset_port(0x0F0Fu);
    gpio_toggle(&g_port, 0x00FFu);
    CHECK_EQ(g_port.ODR, 0x0FF0u);
    CHECK_EQ(g_reads, 1);
    CHECK_EQ(g_bsrr_writes, 1);
    CHECK_EQ(g_odr_writes, 0);
}

TEST(an_isr_change_between_read_and_write_is_not_undone) {
    /* With BSRR, untouched pins can't be overwritten by a stale value. */
    reset_port(0x0000u);
    gpio_set(&g_port, 0x0001u);
    g_port.ODR |= 0x8000u; /* "ISR" drives pin 15 */
    gpio_clear(&g_port, 0x0001u);
    CHECK_EQ(g_port.ODR, 0x8000u);
}

TEST(read_input) {
    reset_port(0);
    *(volatile uint32_t *)&g_port.IDR = 0x0024u;
    CHECK(gpio_read_input(&g_port, 2));
    CHECK(!gpio_read_input(&g_port, 3));
    CHECK(gpio_read_input(&g_port, 5));
}
