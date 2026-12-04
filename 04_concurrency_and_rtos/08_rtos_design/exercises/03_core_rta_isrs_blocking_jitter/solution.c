/*
 * Solution 03 - Response-time analysis with ISRs, context switches, blocking and jitter
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t c; /* worst-case execution time */
    uint32_t t; /* period (or minimum inter-arrival time) */
    uint32_t d; /* relative deadline, d <= t */
    uint32_t j; /* release jitter */
    uint32_t b; /* blocking: longest lower-priority critical section it can wait for */
} rt_task_t;  /* all times in microseconds */

typedef struct {
    uint32_t c; /* handler WCET */
    uint32_t t; /* minimum time between two interrupts */
} isr_t;

/* ===================== SOLUTION ===================== */

/* Insertion sort: stable, allocation-free, and the task count is small. */
void dm_sort(rt_task_t *tasks, size_t n) {
    for (size_t i = 1; i < n; i++) {
        const rt_task_t key = tasks[i];
        size_t k = i;
        while (k > 0 && tasks[k - 1].d > key.d) {
            tasks[k] = tasks[k - 1];
            k--;
        }
        tasks[k] = key;
    }
}

static uint64_t ceil_div(uint64_t a, uint64_t b) { return (a + b - 1u) / b; }

/* Response-time analysis of tasks[] in their current order (index 0 = highest priority).
 * Every ISR preempts every task. Each task job also pays `cs` twice (switch in, switch out), so
 * its effective execution time is c + 2 * cs, both for itself and as interference. resp[i] gets
 * the response time (including its own jitter), or UINT32_MAX if it exceeds d. Returns true if
 * every task meets its deadline. */
bool rta_analyse(const isr_t *isrs, size_t n_isr, const rt_task_t *tasks, size_t n, uint32_t cs,
                 uint32_t *resp) {
    bool all_ok = true;
    for (size_t i = 0; i < n; i++) {
        const rt_task_t *me = &tasks[i];
        const uint64_t own = (uint64_t)me->c + 2u * cs + me->b;
        uint64_t w = own;
        resp[i] = UINT32_MAX;
        for (;;) {
            uint64_t next = own;
            for (size_t k = 0; k < n_isr; k++) {
                next += ceil_div(w, isrs[k].t) * isrs[k].c;
            }
            for (size_t k = 0; k < i; k++) {
                next += ceil_div(w + tasks[k].j, tasks[k].t) * ((uint64_t)tasks[k].c + 2u * cs);
            }
            if (next + me->j > me->d) {
                all_ok = false; /* w only grows: once past the deadline, it stays past */
                break;
            }
            if (next == w) {
                resp[i] = (uint32_t)(w + me->j);
                break;
            }
            w = next;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static const isr_t kIsrs[] = {
    {20, 500}, /* CAN RX: 20 us, at most every 500 us */
    {5, 100},  /* encoder edge: 5 us, at most every 100 us */
};

static void test_plain_rta_without_overheads(void) {
    const rt_task_t set[] = {
        {150, 1000, 800, 0, 0},
        {400, 2000, 2000, 100, 50},
        {900, 5000, 4000, 0, 120},
        {1500, 10000, 10000, 0, 0},
    };
    uint32_t r[4];
    check(rta_analyse(NULL, 0, set, 4, 0, r), __LINE__);
    check_eq((uintmax_t)r[0], 150u, __LINE__);
    check_eq((uintmax_t)r[1], 700u, __LINE__);  /* 400 + 50 + 150 = 600, + its own jitter 100 */
    check_eq((uintmax_t)r[2], 1720u, __LINE__);
    check_eq((uintmax_t)r[3], 3800u, __LINE__);
}

static void test_isrs_and_context_switches(void) {
    const rt_task_t set[] = {
        {150, 1000, 800, 0, 0},
        {400, 2000, 2000, 100, 50},
        {900, 5000, 4000, 0, 120},
        {1500, 10000, 10000, 0, 0},
    };
    uint32_t r[4];
    check(rta_analyse(kIsrs, 2, set, 4, 10, r), __LINE__);
    check_eq((uintmax_t)r[0], 200u, __LINE__); /* 150 + 2*10 + 20 + 2*5 */
    check_eq((uintmax_t)r[1], 820u, __LINE__);
    check_eq((uintmax_t)r[2], 2645u, __LINE__);
    check_eq((uintmax_t)r[3], 5000u, __LINE__);
}

static void test_a_missed_deadline_is_reported(void) {
    const rt_task_t set[] = {{150, 1000, 800, 0, 0}, {400, 2000, 600, 0, 0}};
    uint32_t r[2];
    check(!rta_analyse(kIsrs, 2, set, 2, 10, r), __LINE__);
    check_eq((uintmax_t)r[0], 200u, __LINE__);
    check_eq((uintmax_t)r[1], (uintmax_t)UINT32_MAX, __LINE__);
}

static void test_deadline_monotonic_order(void) {
    rt_task_t set[] = {
        {100, 10000, 10000, 0, 0}, /* a */
        {100, 5000, 2000, 0, 0},   /* b: tight deadline, long period */
        {100, 2000, 2000, 0, 0},   /* c: same deadline as b, comes after it */
        {100, 1000, 1000, 0, 0},   /* d */
    };
    dm_sort(set, 4);
    check_eq((uintmax_t)set[0].d, 1000u, __LINE__);
    check_eq((uintmax_t)set[1].t, 5000u, __LINE__); /* b before c: stable */
    check_eq((uintmax_t)set[2].t, 2000u, __LINE__);
    check_eq((uintmax_t)set[3].d, 10000u, __LINE__);
}

static void test_deadline_monotonic_rescues_a_set_rate_monotonic_fails(void) {
    /* In rate-monotonic order (by period) the tight-deadline task comes last and misses. */
    rt_task_t set[] = {
        {300, 1000, 1000, 0, 0},
        {300, 2000, 400, 0, 0}, /* deadline 400 us */
    };
    uint32_t r[2];
    check(!rta_analyse(NULL, 0, set, 2, 0, r), __LINE__);
    dm_sort(set, 2);
    check(rta_analyse(NULL, 0, set, 2, 0, r), __LINE__);
    check_eq((uintmax_t)r[0], 300u, __LINE__);
    check_eq((uintmax_t)r[1], 600u, __LINE__);
}

int main(void) {
    run("plain rta without overheads", test_plain_rta_without_overheads);
    run("isrs and context switches", test_isrs_and_context_switches);
    run("a missed deadline is reported", test_a_missed_deadline_is_reported);
    run("deadline monotonic order", test_deadline_monotonic_order);
    run("deadline monotonic rescues a set rate monotonic fails",
        test_deadline_monotonic_rescues_a_set_rate_monotonic_fails);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
