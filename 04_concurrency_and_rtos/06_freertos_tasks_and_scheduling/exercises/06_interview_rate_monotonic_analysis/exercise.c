/*
 * Exercise 06 - interview (30-40 min) - Is this task set schedulable? Rate-monotonic analysis
 *
 * "Here are three periodic tasks with their worst-case execution times. Will they meet their
 * deadlines on a fixed-priority RTOS?" Answer it two ways:
 *
 * 1. Liu & Layland utilisation bound (sufficient, not necessary): with rate-monotonic
 *    priorities (shorter period = higher priority) and deadline = period, n tasks are
 *    schedulable if U = Σ Cᵢ/Tᵢ ≤ n (2^(1/n) − 1). That's 1.0 for 1 task, about 0.828 for 2,
 *    0.780 for 3, and tends to ln 2 ≈ 0.693.
 * 2. Response-time analysis (exact for this model): for task i, iterate Rᵢ = Cᵢ + Σ_{j higher
 *    priority} ⌈Rᵢ / Tⱼ⌉ · Cⱼ, starting from Rᵢ = Cᵢ, until it converges (schedulable if Rᵢ ≤
 *    Tᵢ) or exceeds Tᵢ (not schedulable).
 *
 *     // same time unit, deadline = period
 *     typedef struct { uint32_t period; uint32_t wcet; } rt_task_t;
 *
 *     // Total utilisation.
 *     double rm_utilisation(const rt_task_t *t, size_t n);
 *     // Liu & Layland bound for n tasks.
 *     double rm_bound(size_t n);
 *     // Sort by period ascending (RM priority order), then compute each task's worst-case response
 *     // time into resp[] (in the sorted order; UINT32_MAX if it misses its deadline).
 *     // Returns true if every task meets its deadline. n <= 16.
 *     bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* EMB-EXTRA-FLAGS: -lm */

typedef struct {
    uint32_t period;
    uint32_t wcet;
} rt_task_t;

/* ===================== YOUR CODE ===================== */

double rm_utilisation(const rt_task_t *t, size_t n) {
    (void)t;
    (void)n;
    return 0.0; /* TODO */
}

double rm_bound(size_t n) {
    (void)n;
    return 0.0; /* TODO */
}

bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp) {
    (void)t;
    (void)n;
    (void)resp;
    return false; /* TODO */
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

static int check_near(double got, double want, double tol, int line) {
    const double diff = got > want ? got - want : want - got;
    if (!(diff <= tol)) {
        printf("      line %d: got %g, expected %g (+/- %g)\n", line, got, want, tol);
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

static void test_bound_values(void) {
    check_near(rm_bound(1), 1.0, 1e-9, __LINE__);
    check_near(rm_bound(2), 0.828427, 1e-5, __LINE__);
    check_near(rm_bound(3), 0.779763, 1e-5, __LINE__);
    check(rm_bound(100) > 0.693 && rm_bound(100) < 0.7, __LINE__);
}

static void test_classic_three_task_set(void) {
    /* given out of order on purpose: the function sorts by period */
    rt_task_t t[3] = {{100, 20}, {50, 12}, {200, 40}};
    uint32_t r[3] = {0};
    check_near(rm_utilisation(t, 3), 0.64, 1e-9, __LINE__);
    check(rm_response_times(t, 3, r), __LINE__);
    check_eq((uintmax_t)t[0].period, 50u, __LINE__);
    check_eq((uintmax_t)r[0], 12u, __LINE__);
    check_eq((uintmax_t)r[1], 32u, __LINE__);  /* 20 + 12 */
    /* R: 40 -> 40+12+20 = 72 -> 40+24+20 = 84 -> 84 (converged) */
    check_eq((uintmax_t)r[2], 84u, __LINE__);
}

static void test_fails_the_bound_but_passes_rta(void) {
    /* harmonic periods schedule up to U = 1 under RM */
    rt_task_t t[3] = {{10, 5}, {20, 5}, {40, 10}};
    uint32_t r[3] = {0};
    check_near(rm_utilisation(t, 3), 1.0, 1e-9, __LINE__);
    check(rm_utilisation(t, 3) > rm_bound(3), __LINE__);
    check(rm_response_times(t, 3, r), __LINE__);
    check_eq((uintmax_t)r[2], 40u, __LINE__);
}

static void test_unschedulable_set(void) {
    rt_task_t t[2] = {{10, 6}, {15, 6}};
    uint32_t r[2] = {0};
    check(!rm_response_times(t, 2, r), __LINE__);
    check_eq((uintmax_t)r[0], 6u, __LINE__);
    check_eq((uintmax_t)r[1], (uintmax_t)UINT32_MAX, __LINE__);
}

int main(void) {
    run("bound values", test_bound_values);
    run("classic three task set", test_classic_three_task_set);
    run("fails the bound but passes rta", test_fails_the_bound_but_passes_rta);
    run("unschedulable set", test_unschedulable_set);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. rm_bound(n) = n * (pow(2.0, 1.0 / n) - 1.0).
 *
 * 2. Integer ceiling: (a + b - 1) / b. Iterate until R stops changing. It increases monotonically,
 *    so stop as soon as R > Tᵢ.
 *
 * 3. A task set can fail the utilisation test and still pass RTA. The checks include one, so don't
 *    short-circuit on the bound.
 *
 * FOLLOW-UP QUESTIONS
 *   - What breaks the model? Blocking on shared resources (add a blocking term Bᵢ, bounded by
 *     priority inheritance or ceiling), jitter, ISRs (treat them as the highest-priority tasks),
 *     and context-switch overhead.
 *   - Why is rate-monotonic optimal among fixed-priority schemes for implicit deadlines, and what
 *     does EDF achieve instead (U ≤ 1)?
 */
