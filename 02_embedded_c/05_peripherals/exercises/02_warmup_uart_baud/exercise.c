/*
 * Exercise 02 - warm-up (15-20 min) - Compute a UART baud-rate register and its error
 *
 * An STM32 USART derives the bit rate from its clock with a fractional divider USARTDIV,
 * encoded in BRR:
 *
 * - Oversampling by 16: BRR = round(16 * USARTDIV) = round(f_clk / baud). The low 4 bits are
 *   the fraction, the rest the mantissa.
 * - Oversampling by 8 (allows twice the bit rate): let D = round(2 * f_clk / baud), which is
 *   USARTDIV in eighths. Then BRR = (D & ~0xF) | ((D & 0x7) >> 1): the fraction keeps 3 bits,
 *   shifted right by one, and bit 3 must be 0.
 *
 * Receivers tolerate roughly ±2-3 % total error between two ends, so the divider's error
 * matters.
 *
 *     // Returns false if the result is invalid (USARTDIV < 1, i.e. BRR < 16 in 16x mode or D <
 *     // 16 in 8x mode) or the bit rate error exceeds +-2.5 %. On success stores BRR and the
 *     // error in parts per million (actual - requested) / requested.
 *     bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm);
 *
 * The actual bit rate is f_clk / BRR (16x) or 2 * f_clk / D (8x).
 *
 * Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm) {
    /* TODO */
    (void)over8;
    *brr = f_clk / baud; /* truncates, ignores 8x mode, never checks the error */
    *error_ppm = 0;
    return true;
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

static void test_sixteen_times_oversampling(void) {
    uint32_t brr = 0;
    int32_t err = 0;
    if (!check(uart_brr(42000000u, 115200u, false, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 365, __LINE__);
    check(err < 0 && err > -2000, __LINE__);
    if (!check(uart_brr(16000000u, 9600u, false, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 1667, __LINE__); /* 16e6 / 9600 = 1666.67 */
    check(err > -500 && err < 0, __LINE__);
    if (!check(uart_brr(84000000u, 1000000u, false, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 84, __LINE__);
    check_eq((uintmax_t)err, 0, __LINE__);
}

static void test_eight_times_oversampling(void) {
    uint32_t brr = 0;
    int32_t err = 0;
    /* 84 MHz, 921600 baud: D = round(168e6 / 921600) = 182 = 0xB6: BRR = 0xB0 | (6 >> 1) = 0xB3 */
    if (!check(uart_brr(84000000u, 921600u, true, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 0xB3, __LINE__);
    check(err > -3000 && err < 3000, __LINE__);
    /* D = 16: USARTDIV = 2 */
    if (!check(uart_brr(16000000u, 2000000u, true, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 0x10, __LINE__);
    check_eq((uintmax_t)err, 0, __LINE__);
}

static void test_rejected_configurations(void) {
    uint32_t brr = 0;
    int32_t err = 0;
    check(!uart_brr(16000000u, 2000000u, false, &brr, &err), __LINE__); /* USARTDIV < 1 at 16x */
    /* BRR 9 for 8.68: error -3.5 % */
    check(!uart_brr(8000000u, 921600u, false, &brr, &err), __LINE__);
    check(!uart_brr(16000000u, 0u, false, &brr, &err), __LINE__);
}

int main(void) {
    run("sixteen times oversampling", test_sixteen_times_oversampling);
    run("eight times oversampling", test_eight_times_oversampling);
    run("rejected configurations", test_rejected_configurations);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Round-to-nearest division: (a + b / 2) / b.
 *
 * 2. Compute the error in 64-bit arithmetic: ((int64_t)actual - baud) * 1000000 / baud.
 *
 * 3. At 42 MHz, 115200 baud with 16x oversampling gives BRR = 365 (0x16D) and about -0.11 % error.
 */
