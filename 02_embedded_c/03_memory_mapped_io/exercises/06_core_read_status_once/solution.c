/*
 * Solution 06 - Read a status register exactly once
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
} uart_regs_t;
#define UART_SR_FE (1u << 1)
#define UART_SR_NE (1u << 2)
#define UART_SR_ORE (1u << 3)
#define UART_SR_RXNE (1u << 5)
typedef struct {
    uint32_t overruns, framing, noise;
} uart_stats_t;
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);

/* ===================== SOLUTION ===================== */

int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats) {
    uint32_t sr = mmio_read(&u->SR); /* one snapshot drives every decision */
    if ((sr & (UART_SR_RXNE | UART_SR_ORE | UART_SR_NE | UART_SR_FE)) == 0u) {
        return -1;
    }
    /* Reading DR after SR clears RXNE and completes the error-clear sequence. */
    uint8_t byte = (uint8_t)(mmio_read(&u->DR) & 0xFFu);
    if (sr & UART_SR_ORE) {
        stats->overruns++;
    }
    if (sr & UART_SR_FE) {
        stats->framing++;
    }
    if (sr & UART_SR_NE) {
        stats->noise++;
    }
    if (sr & (UART_SR_FE | UART_SR_NE)) {
        return -2;
    }
    return (sr & UART_SR_RXNE) ? (int)byte : -1;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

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

static void test_nothing_pending(void) {
    uart_stats_t s = {0, 0, 0};
    arrive(0, 0x55);
    check_eq((uintmax_t)uart_rx_poll(&g_uart, &s), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)g_sr_reads, 1, __LINE__);
    check_eq((uintmax_t)g_dr_reads, 0, __LINE__);
}

static void test_good_byte(void) {
    uart_stats_t s = {0, 0, 0};
    arrive(UART_SR_RXNE, 0x41);
    check_eq((uintmax_t)uart_rx_poll(&g_uart, &s), 0x41, __LINE__);
    check_eq((uintmax_t)g_sr_reads, 1, __LINE__);
    check_eq((uintmax_t)g_dr_reads, 1, __LINE__);
    check_eq((uintmax_t)g_uart.SR, 0, __LINE__);
}

static void test_overrun_counts_but_keeps_the_byte(void) {
    uart_stats_t s = {0, 0, 0};
    arrive(UART_SR_RXNE | UART_SR_ORE, 0x7A);
    check_eq((uintmax_t)uart_rx_poll(&g_uart, &s), 0x7A, __LINE__);
    check_eq((uintmax_t)s.overruns, 1, __LINE__);
    /* the overrun flag was cleared, so it isn't counted twice */
    check_eq((uintmax_t)g_uart.SR, 0, __LINE__);
    check_eq((uintmax_t)uart_rx_poll(&g_uart, &s), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)s.overruns, 1, __LINE__);
}

static void test_framing_and_noise_discard_and_clear(void) {
    uart_stats_t s = {0, 0, 0};
    arrive(UART_SR_RXNE | UART_SR_FE | UART_SR_NE, 0x00);
    check_eq((uintmax_t)uart_rx_poll(&g_uart, &s), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)s.framing, 1, __LINE__);
    check_eq((uintmax_t)s.noise, 1, __LINE__);
    check_eq((uintmax_t)g_sr_reads, 1, __LINE__);
    check_eq((uintmax_t)g_dr_reads, 1, __LINE__);
    check_eq((uintmax_t)g_uart.SR, 0, __LINE__);
    /* not stuck in an error loop */
    check_eq((uintmax_t)uart_rx_poll(&g_uart, &s), (uintmax_t)(-1), __LINE__);
}

int main(void) {
    run("nothing pending", test_nothing_pending);
    run("good byte", test_good_byte);
    run("overrun counts but keeps the byte", test_overrun_counts_but_keeps_the_byte);
    run("framing and noise discard and clear", test_framing_and_noise_discard_and_clear);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
