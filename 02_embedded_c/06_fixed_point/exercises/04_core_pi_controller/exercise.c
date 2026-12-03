/*
 * Exercise 04 - core (30-40 min) - A fixed-point PI controller with anti-windup
 *
 * A brushed-motor speed loop on an MCU without an FPU, in Q16.16. Every control step (the
 * sample time is folded into ki):
 *
 *      e     = setpoint - measured
 *      integ = clamp(integ + ki * e, out_min, out_max)   <- anti-windup: the integrator
 *                                                           can't run away
 *      out   = clamp(kp * e + integ, out_min, out_max)
 *
 * Without the integrator clamp, a long saturation (motor stalled, rate-limited setpoint) winds
 * the integrator up far beyond the actuator's range, and the loop then overshoots for a long
 * time after the error reverses. That's integrator windup, a classic field problem.
 *
 *     typedef struct {
 *         int32_t kp, ki;           // Q16.16 gains (ki already multiplied by the sample time)
 *         int32_t out_min, out_max; // Q16.16 actuator limits, e.g. -1.0 .. +1.0 duty
 *         int32_t integ;            // Q16.16 integrator state
 *     } pi_q16_t;
 *
 *     void    pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max);
 *     // returns the output, Q16.16
 *     int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured);
 *     void    pi_reset(pi_q16_t *c);                                       // integ = 0
 *
 * RULES
 *   - All arithmetic in fixed point with 64-bit intermediates: e may be large (it's a difference
 *     of two Q16.16 values), so compute it in 64 bits and saturate.
 *   - Products round to nearest (as in exercise 03).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

#define Q16(x) ((int32_t)((x) * 65536.0))
typedef struct {
    int32_t kp, ki;
    int32_t out_min, out_max;
    int32_t integ;
} pi_q16_t;

/* ===================== YOUR CODE ===================== */

void pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max) {
    c->kp = kp;
    c->ki = ki;
    c->out_min = out_min;
    c->out_max = out_max;
    c->integ = 0;
}

int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured) {
    /* TODO: no anti-windup, no saturation, 32-bit overflow */
    int32_t e = setpoint - measured;
    c->integ += (int32_t)(((int64_t)c->ki * e) >> 16);
    return (int32_t)(((int64_t)c->kp * e) >> 16) + c->integ;
}

void pi_reset(pi_q16_t *c) { c->integ = 0; }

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

/*
 * HINTS (read one at a time)
 *
 * 1. Write static int32_t mul_q16(int32_t a, int32_t b) and static int32_t clamp(int64_t v,
 *    int32_t lo, int32_t hi) first.
 *
 * 2. int64_t e = (int64_t)setpoint - measured; and saturate it to the int32_t range before
 *    multiplying.
 *
 * 3. Clamp the integrator after adding ki * e, and before computing the output.
 */
