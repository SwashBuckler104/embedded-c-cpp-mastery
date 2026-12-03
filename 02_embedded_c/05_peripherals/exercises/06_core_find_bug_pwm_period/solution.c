/*
 * Solution 06 - Find the bug: the 1 kHz PWM that isn't
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t psc, arr, ccr;
} pwm_cfg_t;

/* ===================== SOLUTION ===================== */

bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct,
                   pwm_cfg_t *out) {
    if (f_pwm == 0u || tick_hz == 0u || duty_pct > 100u || tick_hz > f_clk ||
        f_clk % tick_hz != 0u || tick_hz % f_pwm != 0u) {
        return false;
    }
    /* Bug was: both registers hold "divide by N" as N - 1 (the counter counts
     * 0..N-1), and the duty was taken from ARR instead of the period ARR + 1. */
    uint32_t prescale = f_clk / tick_hz;
    uint32_t period = tick_hz / f_pwm; /* counts per PWM period */
    if (prescale > 65536u || period > 65536u) {
        return false;
    }
    out->psc = prescale - 1u;
    out->arr = period - 1u;
    out->ccr = period * duty_pct / 100u; /* 100 % gives ARR + 1: always active */
    return true;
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
