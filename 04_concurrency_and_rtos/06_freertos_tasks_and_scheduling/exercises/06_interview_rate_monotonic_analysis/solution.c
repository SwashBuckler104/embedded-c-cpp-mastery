/*
 * Solution 06 - Is this task set schedulable? Rate-monotonic analysis
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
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

/* ===================== SOLUTION ===================== */

double rm_utilisation(const rt_task_t *t, size_t n) {
    double u = 0.0;
    for (size_t i = 0; i < n; i++) {
        u += (double)t[i].wcet / (double)t[i].period;
    }
    return u;
}

double rm_bound(size_t n) {
    if (n == 0u) {
        return 1.0;
    }
    const double dn = (double)n;
    return dn * (pow(2.0, 1.0 / dn) - 1.0);
}

static void sort_by_period(rt_task_t *t, size_t n) { /* insertion sort: n <= 16 */
    for (size_t i = 1; i < n; i++) {
        const rt_task_t key = t[i];
        size_t j = i;
        while (j > 0u && t[j - 1u].period > key.period) {
            t[j] = t[j - 1u];
            j--;
        }
        t[j] = key;
    }
}

bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp) {
    sort_by_period(t, n);
    bool all_ok = true;
    for (size_t i = 0; i < n; i++) {
        uint64_t r = t[i].wcet;
        for (;;) {
            uint64_t next = t[i].wcet;
            for (size_t j = 0; j < i; j++) { /* interference from higher priorities */
                next += ((r + t[j].period - 1u) / t[j].period) * t[j].wcet;
            }
            if (next > t[i].period) {
                r = UINT64_MAX; /* misses its deadline */
                break;
            }
            if (next == r) {
                break; /* converged */
            }
            r = next;
        }
        if (r == UINT64_MAX) {
            resp[i] = UINT32_MAX;
            all_ok = false;
        } else {
            resp[i] = (uint32_t)r;
        }
    }
    return all_ok;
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
