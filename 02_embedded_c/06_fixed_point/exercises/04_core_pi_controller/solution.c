/*
 * Solution 04 - A fixed-point PI controller with anti-windup
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

#define Q16(x) ((int32_t)((x) * 65536.0))
typedef struct {
    int32_t kp, ki;
    int32_t out_min, out_max;
    int32_t integ;
} pi_q16_t;

/* ===================== SOLUTION ===================== */

static int32_t clamp(int64_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : (int32_t)v);
}

static int32_t mul_q16(int32_t a, int32_t b) {
    int64_t p = (int64_t)a * b;
    return clamp((p + 0x8000) >> 16, INT32_MIN, INT32_MAX); /* arithmetic shift: GCC/Clang */
}

void pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max) {
    c->kp = kp;
    c->ki = ki;
    c->out_min = out_min;
    c->out_max = out_max;
    c->integ = 0;
}

int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured) {
    int32_t e = clamp((int64_t)setpoint - measured, INT32_MIN, INT32_MAX);
    /* Anti-windup by clamping: the integrator never leaves the actuator range. */
    c->integ = clamp((int64_t)c->integ + mul_q16(c->ki, e), c->out_min, c->out_max);
    return clamp((int64_t)mul_q16(c->kp, e) + c->integ, c->out_min, c->out_max);
}

void pi_reset(pi_q16_t *c) { c->integ = 0; }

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

static void test_proportional_and_integral_parts(void) {
    pi_q16_t c;
    pi_init(&c, Q16(0.5), Q16(0.1), Q16(-1.0), Q16(1.0));
    /* error 0.4: P = 0.2, I accumulates 0.04 per step */
    int32_t out = pi_step(&c, Q16(1.0), Q16(0.6));
    check(out >= Q16(0.24) - 2 && out <= Q16(0.24) + 2, __LINE__);
    out = pi_step(&c, Q16(1.0), Q16(0.6));
    check(out >= Q16(0.28) - 2 && out <= Q16(0.28) + 2, __LINE__);
    check(c.integ >= Q16(0.08) - 2 && c.integ <= Q16(0.08) + 2, __LINE__);
}

static void test_output_saturates(void) {
    pi_q16_t c;
    pi_init(&c, Q16(10.0), 0, Q16(-1.0), Q16(1.0));
    check_eq((uintmax_t)pi_step(&c, Q16(5.0), 0), (uintmax_t)Q16(1.0), __LINE__);
    check_eq((uintmax_t)pi_step(&c, -Q16(5.0), 0), (uintmax_t)Q16(-1.0), __LINE__);
}

static void test_no_integrator_windup(void) {
    pi_q16_t c;
    pi_init(&c, Q16(0.2), Q16(0.05), Q16(-1.0), Q16(1.0));
    /* Motor stalled: a large error for a long time. */
    for (int i = 0; i < 1000; i++) {
        pi_step(&c, Q16(10.0), 0);
    }
    check_eq((uintmax_t)c.integ, (uintmax_t)Q16(1.0), __LINE__); /* clamped, not 500 */
    /* The load frees up and the measurement overshoots: the output must come
     * off the limit immediately, not after unwinding hundreds of steps. */
    int32_t out = pi_step(&c, Q16(10.0), Q16(12.0)); /* error -2: P = -0.4 */
    check(out < Q16(0.7), __LINE__);
}

static void test_huge_errors_dont_overflow(void) {
    pi_q16_t c;
    pi_init(&c, Q16(1.0), Q16(1.0), Q16(-100.0), Q16(100.0));
    /* difference doesn't fit in 32 bits */
    check_eq((uintmax_t)pi_step(&c, INT32_MAX, INT32_MIN), (uintmax_t)Q16(100.0), __LINE__);
    check_eq((uintmax_t)pi_step(&c, INT32_MIN, INT32_MAX), (uintmax_t)Q16(-100.0), __LINE__);
    pi_reset(&c);
    check_eq((uintmax_t)c.integ, 0, __LINE__);
}

int main(void) {
    run("proportional and integral parts", test_proportional_and_integral_parts);
    run("output saturates", test_output_saturates);
    run("no integrator windup", test_no_integrator_windup);
    run("huge errors dont overflow", test_huge_errors_dont_overflow);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
