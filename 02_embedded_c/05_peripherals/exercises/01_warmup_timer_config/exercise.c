/*
 * Exercise 01 - warm-up (15-20 min) - Choose prescaler and auto-reload for a timer frequency
 *
 * A 16-bit timer divides its input clock twice: f = f_clk / ((PSC + 1) * (ARR + 1)), with both
 * PSC and ARR in 0..65535. For PWM you want the largest ARR (the most duty-cycle steps), so
 * pick the smallest prescaler that makes ARR fit.
 *
 *     // Find PSC and ARR for f_target (Hz). Let N = round(f_clk / f_target); use the smallest
 *     // divider P = PSC + 1 with ceil(N / P) <= 65536, then ARR + 1 = round(N / P).
 *     // Returns false if f_target is 0, above f_clk, or N > 65536 * 65536.
 *     bool timer_config(uint32_t f_clk, uint32_t f_target, uint32_t *psc, uint32_t *arr);
 *
 *     // CCR for a duty cycle in per mille (0..1000) of a period with this ARR, rounded.
 *     // 1000 per mille must give CCR = ARR + 1 (output always active).
 *     uint32_t pwm_ccr(uint32_t arr, uint32_t duty_permille);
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

bool timer_config(uint32_t f_clk, uint32_t f_target, uint32_t *psc, uint32_t *arr) {
    /* TODO */
    (void)f_clk;
    (void)f_target;
    *psc = 0;
    *arr = 0;
    return false;
}

uint32_t pwm_ccr(uint32_t arr, uint32_t duty_permille) {
    /* TODO */
    return duty_permille * arr / 1000u;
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

static double freq(uint32_t f_clk, uint32_t psc, uint32_t arr) {
    return (double)f_clk / ((double)(psc + 1u) * (double)(arr + 1u));
}

static void test_exact_divisions(void) {
    uint32_t psc = 0, arr = 0;
    if (!check(timer_config(84000000u, 1000u, &psc, &arr), __LINE__)) return; /* N = 84000 */
    check_eq((uintmax_t)psc, 1, __LINE__);    /* P = 2: smallest with 84000 / P <= 65536 */
    check_eq((uintmax_t)arr, 41999, __LINE__);
    /* 20 kHz motor PWM, N = 3600 */
    if (!check(timer_config(72000000u, 20000u, &psc, &arr), __LINE__)) return;
    check_eq((uintmax_t)psc, 0, __LINE__);
    check_eq((uintmax_t)arr, 3599, __LINE__);
    if (!check(timer_config(1000000u, 1000000u, &psc, &arr), __LINE__)) return;
    check_eq((uintmax_t)psc, 0, __LINE__);
    check_eq((uintmax_t)arr, 0, __LINE__);
}

static void test_slow_and_inexact(void) {
    uint32_t psc = 0, arr = 0;
    if (!check(timer_config(84000000u, 1u, &psc, &arr), __LINE__)) return; /* 1 Hz: N = 84e6 */
    /* ceil(84e6 / 65536) - 1 */
    check_eq((uintmax_t)psc, 1281, __LINE__);
    check(arr <= 65535u, __LINE__);
    double f = freq(84000000u, psc, arr);
    check(f > 0.9999 && f < 1.0001, __LINE__);
    if (!check(timer_config(16000000u, 7u, &psc, &arr), __LINE__)) return;
    f = freq(16000000u, psc, arr);
    check(f > 6.999 && f < 7.001, __LINE__);
}

static void test_impossible_requests(void) {
    uint32_t psc = 7, arr = 7;
    check(!timer_config(16000000u, 0u, &psc, &arr), __LINE__);
    check(!timer_config(16000000u, 32000000u, &psc, &arr), __LINE__);
    check(!timer_config(4294967295u, 0u, &psc, &arr), __LINE__);
}

static void test_duty_cycles(void) {
    check_eq((uintmax_t)pwm_ccr(999, 0), 0, __LINE__);
    check_eq((uintmax_t)pwm_ccr(999, 250), 250, __LINE__);
    check_eq((uintmax_t)pwm_ccr(999, 1000), 1000, __LINE__); /* ARR + 1: always active */
    check_eq((uintmax_t)pwm_ccr(41999, 500), 21000, __LINE__);
    check_eq((uintmax_t)pwm_ccr(2, 500), 2, __LINE__); /* 1.5 counts rounds to 2 */
}

int main(void) {
    run("exact divisions", test_exact_divisions);
    run("slow and inexact", test_slow_and_inexact);
    run("impossible requests", test_impossible_requests);
    run("duty cycles", test_duty_cycles);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Compute N in 64-bit arithmetic: (f_clk + f_target / 2) / f_target.
 *
 * 2. Smallest P with N / P <= 65536 (rounded up): P = ceil(N / 65536), at least 1.
 *
 * 3. pwm_ccr = (duty * (arr + 1) + 500) / 1000. Use arr + 1, the number of counts per period, not
 *    arr.
 */
