#include <string.h>

#include "api.h"
#include "emb_test.h"

/* --- simulated USART receiver ------------------------------------------- */
static uart_regs_t g_uart;
static unsigned g_sr_reads, g_dr_reads;
static int g_sr_read_since_dr; /* error flags clear on SR-read-then-DR-read */

uint32_t mmio_read(const volatile uint32_t *reg) {
    if (reg == &g_uart.SR) {
        g_sr_reads++;
        g_sr_read_since_dr = 1;
        return g_uart.SR;
    }
    if (reg == &g_uart.DR) {
        g_dr_reads++;
        uint32_t v = g_uart.DR;
        g_uart.SR &= ~UART_SR_RXNE;
        if (g_sr_read_since_dr) {
            g_uart.SR &= ~(UART_SR_ORE | UART_SR_NE | UART_SR_FE);
        }
        g_sr_read_since_dr = 0;
        return v;
    }
    return *reg;
}

void mmio_write(volatile uint32_t *reg, uint32_t value) { *reg = value; }

static void arrive(uint32_t flags, uint8_t byte) {
    g_uart.SR = flags;
    g_uart.DR = byte;
    g_sr_reads = g_dr_reads = 0;
}

TEST(nothing_pending) {
    uart_stats_t s = {0, 0, 0};
    arrive(0, 0x55);
    CHECK_EQ(uart_rx_poll(&g_uart, &s), -1);
    CHECK_EQ(g_sr_reads, 1);
    CHECK_EQ(g_dr_reads, 0);
}

TEST(good_byte) {
    uart_stats_t s = {0, 0, 0};
    arrive(UART_SR_RXNE, 0x41);
    CHECK_EQ(uart_rx_poll(&g_uart, &s), 0x41);
    CHECK_EQ(g_sr_reads, 1);
    CHECK_EQ(g_dr_reads, 1);
    CHECK_EQ(g_uart.SR, 0);
}

TEST(overrun_counts_but_keeps_the_byte) {
    uart_stats_t s = {0, 0, 0};
    arrive(UART_SR_RXNE | UART_SR_ORE, 0x7A);
    CHECK_EQ(uart_rx_poll(&g_uart, &s), 0x7A);
    CHECK_EQ(s.overruns, 1);
    CHECK_EQ(g_uart.SR, 0); /* the overrun flag was cleared, so it isn't counted twice */
    CHECK_EQ(uart_rx_poll(&g_uart, &s), -1);
    CHECK_EQ(s.overruns, 1);
}

TEST(framing_and_noise_discard_and_clear) {
    uart_stats_t s = {0, 0, 0};
    arrive(UART_SR_RXNE | UART_SR_FE | UART_SR_NE, 0x00);
    CHECK_EQ(uart_rx_poll(&g_uart, &s), -2);
    CHECK_EQ(s.framing, 1);
    CHECK_EQ(s.noise, 1);
    CHECK_EQ(g_sr_reads, 1);
    CHECK_EQ(g_dr_reads, 1);
    CHECK_EQ(g_uart.SR, 0);
    CHECK_EQ(uart_rx_poll(&g_uart, &s), -1); /* not stuck in an error loop */
}
