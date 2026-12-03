/*
 * Exercise 06 - core (10-15 min) - Find the bug: the 1 kHz PWM that isn't
 *
 * A motor controller configures its PWM timer from a requested frequency and duty cycle:
 *
 *     typedef struct { uint32_t psc, arr, ccr; } pwm_cfg_t;
 *     // f_pwm in Hz, duty in percent (0..100). The counter runs at f_clk / (psc + 1) and the
 *     // period is arr + 1 counts; the output is active while CNT < CCR.
 *     bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct,
 *                        pwm_cfg_t *out);
 *
 * Measured on a scope: at "1 kHz" the frequency is 999 Hz, at "20 kHz" it's 19.96 kHz, and the
 * "100 % duty" setting still produces a short low pulse every period, which the gate driver's
 * bootstrap capacitor happens to need but the brake mode doesn't tolerate. Find both bugs in
 * exercise.c.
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

typedef struct {
    uint32_t psc, arr, ccr;
} pwm_cfg_t;

/* ===================== YOUR CODE ===================== */

bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct,
                   pwm_cfg_t *out) {
    if (f_pwm == 0u || tick_hz == 0u || duty_pct > 100u || tick_hz > f_clk ||
        f_clk % tick_hz != 0u || tick_hz % f_pwm != 0u) {
        return false;
    }
    out->psc = f_clk / tick_hz;
    out->arr = tick_hz / f_pwm;
    out->ccr = out->arr * duty_pct / 100u;
    return out->psc <= 65536u && out->arr <= 65536u;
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

static uint32_t freq(uint32_t f_clk, const pwm_cfg_t *c) {
    return f_clk / ((c->psc + 1u) * (c->arr + 1u));
}

static void test_frequency_is_exact(void) {
    pwm_cfg_t c;
    if (!check(pwm_configure(84000000u, 1000u, 1000000u, 50, &c), __LINE__)) return;
    check_eq((uintmax_t)c.psc, 83, __LINE__);
    check_eq((uintmax_t)c.arr, 999, __LINE__);
    check_eq((uintmax_t)freq(84000000u, &c), 1000, __LINE__);
    if (!check(pwm_configure(72000000u, 20000u, 72000000u, 50, &c), __LINE__)) return;
    check_eq((uintmax_t)freq(72000000u, &c), 20000, __LINE__);
}

static void test_duty_endpoints(void) {
    pwm_cfg_t c;
    if (!check(pwm_configure(84000000u, 1000u, 1000000u, 100, &c), __LINE__)) return;
    check_eq((uintmax_t)c.ccr, (uintmax_t)(c.arr + 1u), __LINE__); /* never goes low */
    if (!check(pwm_configure(84000000u, 1000u, 1000000u, 0, &c), __LINE__)) return;
    check_eq((uintmax_t)c.ccr, 0, __LINE__);
    if (!check(pwm_configure(84000000u, 1000u, 1000000u, 25, &c), __LINE__)) return;
    check_eq((uintmax_t)c.ccr, 250, __LINE__);
}

static void test_invalid_requests(void) {
    pwm_cfg_t c;
    check(!pwm_configure(84000000u, 0u, 1000000u, 50, &c), __LINE__);
    check(!pwm_configure(84000000u, 1000u, 1000000u, 101, &c), __LINE__);
    check(!pwm_configure(84000000u, 3u, 1000000u, 50, &c), __LINE__); /* 1e6 / 3 isn't whole */
    check(!pwm_configure(84000000u, 10u, 1000000u, 50, &c), __LINE__); /* 100000 counts > 65536 */
}

int main(void) {
    run("frequency is exact", test_frequency_is_exact);
    run("duty endpoints", test_duty_endpoints);
    run("invalid requests", test_invalid_requests);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Write down the timer's frequency formula and plug in the register values the code computes.
 *
 * 2. The period is ARR + 1 counts, so for N counts the register must hold N - 1. The prescaler has
 *    the same off-by-one.
 *
 * 3. Duty: the output is active while CNT < CCR, and CNT runs 0..ARR, so 100 % needs CCR = ARR +
 *    1. Compute the duty from the period in counts (ARR + 1), not from ARR.
 */
