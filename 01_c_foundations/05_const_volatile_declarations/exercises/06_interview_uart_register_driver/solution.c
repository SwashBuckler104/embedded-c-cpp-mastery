/*
 * Solution 06 - Write a polled UART driver from a register map
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    volatile uint32_t SR;  /* 0x00 */
    volatile uint32_t DR;  /* 0x04 */
    volatile uint32_t BRR; /* 0x08 */
    volatile uint32_t CR1; /* 0x0C */
} uart_regs_t;

_Static_assert(offsetof(uart_regs_t, SR) == 0x00, "SR offset");
_Static_assert(offsetof(uart_regs_t, DR) == 0x04, "DR offset");
_Static_assert(offsetof(uart_regs_t, BRR) == 0x08, "BRR offset");
_Static_assert(offsetof(uart_regs_t, CR1) == 0x0C, "CR1 offset");

#define UART_SR_TXE (1u << 7)
#define UART_SR_RXNE (1u << 5)
#define UART_SR_ORE (1u << 3)
#define UART_CR1_UE (1u << 13)
#define UART_CR1_TE (1u << 3)
#define UART_CR1_RE (1u << 2)

/* ===================== SOLUTION ===================== */

bool uart_init(uart_regs_t *u, uint32_t pclk_hz, uint32_t baud) {
    if (baud == 0u) {
        return false;
    }
    const uint64_t div = ((uint64_t)pclk_hz + baud / 2u) / baud;
    if (div == 0u || div > 0xFFFFu) {
        return false;
    }
    u->CR1 = 0u;               /* configure with the peripheral disabled */
    u->BRR = (uint32_t)div;
    u->CR1 = UART_CR1_UE | UART_CR1_TE | UART_CR1_RE;
    return true;
}

bool uart_putc(uart_regs_t *u, uint8_t c, uint32_t max_polls, void (*tick)(void)) {
    for (uint32_t i = 0; i < max_polls; i++) {
        if ((u->SR & UART_SR_TXE) != 0u) {
            u->DR = c;
            return true;
        }
        if (i + 1u < max_polls) {
            tick();
        }
    }
    return false;
}

int uart_getc(uart_regs_t *u) {
    const uint32_t sr = u->SR; /* one read; decide from the snapshot */
    if ((sr & UART_SR_ORE) != 0u) {
        (void)u->DR;           /* SR-then-DR read sequence clears the overrun */
        return -2;
    }
    if ((sr & UART_SR_RXNE) != 0u) {
        return (int)(u->DR & 0xFFu);
    }
    return -1;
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

static uart_regs_t s_uart;
static uint32_t s_ticks;
static uint32_t s_txe_after;

static void tick(void) {
    if (++s_ticks == s_txe_after) {
        s_uart.SR |= UART_SR_TXE;
    }
}

static void test_init_programs_divider_and_enables_last(void) {
    s_uart.CR1 = 0xFFFFFFFFu;
    s_uart.BRR = 0;
    check(uart_init(&s_uart, 16000000u, 115200u), __LINE__);
    check_eq((uintmax_t)s_uart.BRR, 139, __LINE__); /* 138.9 rounds to 139 */
    check_eq((uintmax_t)s_uart.CR1, (uintmax_t)(UART_CR1_UE | UART_CR1_TE | UART_CR1_RE), __LINE__);
}

static void test_init_rejects_bad_parameters(void) {
    s_uart.BRR = 77;
    s_uart.CR1 = 0x5;
    check(!uart_init(&s_uart, 16000000u, 0u), __LINE__);
    check(!uart_init(&s_uart, 100u, 1000u), __LINE__);          /* divider rounds to 0 */
    check(!uart_init(&s_uart, 0xFFFFFFFFu, 9600u), __LINE__);   /* divider > 0xFFFF */
    check_eq((uintmax_t)s_uart.BRR, 77, __LINE__);                         /* untouched */
    check_eq((uintmax_t)s_uart.CR1, 0x5, __LINE__);
    check(uart_init(&s_uart, 0xFFFFFFFFu, 0xFFFFFFFFu), __LINE__); /* no overflow in rounding */
    check_eq((uintmax_t)s_uart.BRR, 1, __LINE__);
}

static void test_putc_waits_for_txe(void) {
    s_uart.SR = 0;
    s_uart.DR = 0;
    s_ticks = 0;
    s_txe_after = 3;
    check(uart_putc(&s_uart, 'K', 10, tick), __LINE__);
    check_eq((uintmax_t)s_uart.DR, 'K', __LINE__);
    check_eq((uintmax_t)s_ticks, 3, __LINE__);
}

static void test_putc_times_out_without_writing(void) {
    s_uart.SR = 0;
    s_uart.DR = 0x1234;
    s_ticks = 0;
    s_txe_after = 1000;
    check(!uart_putc(&s_uart, 'X', 5, tick), __LINE__);
    check_eq((uintmax_t)s_uart.DR, 0x1234, __LINE__);
    check_eq((uintmax_t)s_ticks, 4, __LINE__);
}

static void test_getc_paths(void) {
    s_uart.SR = 0;
    check_eq((uintmax_t)uart_getc(&s_uart), (uintmax_t)(-1), __LINE__);
    s_uart.SR = UART_SR_RXNE;
    s_uart.DR = 0x1A5; /* upper bits must be masked off */
    check_eq((uintmax_t)uart_getc(&s_uart), 0xA5, __LINE__);
    s_uart.SR = UART_SR_RXNE | UART_SR_ORE;
    check_eq((uintmax_t)uart_getc(&s_uart), (uintmax_t)(-2), __LINE__);
    s_uart.SR = UART_SR_RXNE;
    s_uart.DR = 0xFF;
    check_eq((uintmax_t)uart_getc(&s_uart), 0xFF, __LINE__); /* 0xFF is data, not an error code */
}

int main(void) {
    run("init programs divider and enables last", test_init_programs_divider_and_enables_last);
    run("init rejects bad parameters", test_init_rejects_bad_parameters);
    run("putc waits for txe", test_putc_waits_for_txe);
    run("putc times out without writing", test_putc_times_out_without_writing);
    run("getc paths", test_getc_paths);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
