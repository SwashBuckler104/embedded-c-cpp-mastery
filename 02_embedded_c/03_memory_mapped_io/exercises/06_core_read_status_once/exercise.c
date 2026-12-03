/*
 * Exercise 06 - core (25-30 min) - Read a status register exactly once
 *
 * A UART's status register SR and data register DR have the side effects of STM32 USART
 * receivers:
 *
 *   SR bit  Name  Meaning                                                 Cleared by
 *   5       RXNE  a byte is waiting in DR                                 reading DR
 *   3       ORE   overrun: a byte arrived while DR was full and was lost  reading SR, then DR
 *   2       NE    noise detected on the byte in DR                        reading SR, then DR
 *   1       FE    framing error on the byte in DR                         reading SR, then DR
 *
 *     // Poll once. Returns the byte (0-255) if a good byte was received, -1 if nothing arrived,
 *     // or -2 if a byte arrived with a framing or noise error (it's discarded and counted). An
 *     // overrun is counted, but the byte in DR is still good and is returned.
 *     int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats);
 *
 * RULES
 *   - Read SR once per call, into a local, and decide everything from that snapshot. (Each read
 *     of a register with side effects can change it, and reading it twice can tear a decision in
 *     half.)
 *   - Read DR once, and only if SR shows RXNE or any error, so the error flags clear. Never read
 *     DR when nothing is pending (on real hardware that can be harmless, or it can pop a stale
 *     byte).
 *   - Use only mmio_read/mmio_write. The checks models the hardware and counts accesses.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats) {
    /* TODO: this version rereads SR for every decision and never clears errors */
    if (mmio_read(&u->SR) & UART_SR_ORE) {
        stats->overruns++;
    }
    if (mmio_read(&u->SR) & (UART_SR_FE | UART_SR_NE)) {
        return -2;
    }
    if (mmio_read(&u->SR) & UART_SR_RXNE) {
        return (int)(mmio_read(&u->DR) & 0xFFu);
    }
    return -1;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. uint32_t sr = mmio_read(&u->SR); then test bits of sr, never u->SR again.
 *
 * 2. If sr & (RXNE | ORE | NE | FE): read DR once. That completes the clear sequence for all the
 *    error flags at the same time.
 *
 * 3. Order the decisions: count every error flag that's set, then return -2 for FE or NE, else the
 *    byte if RXNE was set.
 */
