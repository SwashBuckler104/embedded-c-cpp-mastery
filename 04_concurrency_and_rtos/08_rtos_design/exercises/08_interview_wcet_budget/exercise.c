/*
 * Exercise 08 - interview (30-40 min) - How much CPU can the new feature have?
 *
 * "We want to add obstacle detection at 100 Hz to the flight controller. How much execution
 * time can it have without breaking anything?" The answer isn't 1 − U: the new task delays
 * every lower-priority task, and its own response depends on the ones above it. Sensitivity
 * analysis answers it properly:
 *
 * 1. place the new task at its deadline-monotonic position
 * 2. find the largest WCET for which every task, old and new, still passes response-time
 *    analysis
 *
 * Schedulability can only get worse as the new task's WCET grows, so binary search works.
 *
 *     typedef struct { uint32_t c, t, d; } task_t;
 *     uint32_t max_new_task_wcet(const task_t *tasks, size_t n, uint32_t t, uint32_t d);
 *
 * Implement it in exercise.c. The checks compare with a brute-force search.
 *
 * Follow-ups:
 *
 * 1. Why is the answer usually smaller than (1 − U) · T?
 * 2. The measured WCET of the new code is 60 % of the budget you found. Is that enough margin?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t c, t, d; /* microseconds; d <= t */
} task_t;

/* ===================== YOUR CODE ===================== */

/* `tasks` is schedulable and already in deadline-monotonic order (index 0 = highest priority).
 * A new task with period `t` and deadline `d` is inserted at its deadline-monotonic position
 * (after any existing task with the same deadline). Returns the largest WCET it can have with
 * EVERY task, old and new, still meeting its deadline (plain RTA: no blocking, no jitter), or 0
 * if not even 1 us fits. n <= 15. */
uint32_t max_new_task_wcet(const task_t *tasks, size_t n, uint32_t t, uint32_t d) {
    /* TODO */
    (void)tasks;
    (void)n;
    (void)t;
    (void)d;
    return 0;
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

/* An independent check: linear search with its own RTA, for small budgets only. */
static bool ok_with(const task_t *tasks, size_t n, uint32_t c, uint32_t t, uint32_t d) {
    task_t set[16];
    size_t m = 0;
    bool placed = false;
    for (size_t i = 0; i < n; i++) {
        if (!placed && tasks[i].d > d) {
            set[m++] = (task_t){c, t, d};
            placed = true;
        }
        set[m++] = tasks[i];
    }
    if (!placed) {
        set[m++] = (task_t){c, t, d};
    }
    for (size_t i = 0; i < m; i++) {
        uint32_t r = set[i].c, prev = 0;
        while (r != prev && r <= set[i].d) {
            prev = r;
            r = set[i].c;
            for (size_t k = 0; k < i; k++) {
                r += (prev + set[k].t - 1u) / set[k].t * set[k].c;
            }
        }
        if (r > set[i].d) {
            return false;
        }
    }
    return true;
}

static uint32_t brute_force(const task_t *tasks, size_t n, uint32_t t, uint32_t d) {
    uint32_t best = 0;
    for (uint32_t c = 1; c <= d; c++) {
        if (ok_with(tasks, n, c, t, d)) {
            best = c;
        }
    }
    return best;
}

static const task_t kSet[] = {
    {100, 1000, 1000},  /* 1 kHz attitude loop */
    {500, 4000, 3000},  /* 250 Hz estimator */
    {2000, 20000, 20000}, /* 50 Hz telemetry */
};

static void test_new_task_in_the_middle(void) {
    const uint32_t got = max_new_task_wcet(kSet, 3, 10000, 10000);
    check_eq((uintmax_t)got, (uintmax_t)brute_force(kSet, 3, 10000, 10000), __LINE__);
    check(got > 0u, __LINE__);
}

static void test_new_task_at_the_top_can_starve_the_others(void) {
    /* A 200 us deadline puts it above the 1 kHz loop: every other task pays for it. */
    const uint32_t got = max_new_task_wcet(kSet, 3, 2000, 200);
    check_eq((uintmax_t)got, (uintmax_t)brute_force(kSet, 3, 2000, 200), __LINE__);
    check(got <= 200u, __LINE__);
}

static void test_new_task_at_the_bottom(void) {
    const uint32_t got = max_new_task_wcet(kSet, 3, 100000, 100000);
    check_eq((uintmax_t)got, (uintmax_t)brute_force(kSet, 3, 100000, 100000), __LINE__);
}

static void test_equal_deadline_goes_after_the_existing_task(void) {
    /* Placed after the existing 1000 us-deadline task: R_new = c + 300 <= 1000, so c = 700. */
    const task_t set[] = {{300, 1000, 1000}};
    check_eq((uintmax_t)max_new_task_wcet(set, 1, 1000, 1000), 700u, __LINE__);
    const task_t set2[] = {{300, 1000, 1000}, {200, 3000, 3000}};
    check_eq((uintmax_t)max_new_task_wcet(set2, 2, 5000, 1000),
             (uintmax_t)brute_force(set2, 2, 5000, 1000), __LINE__);
}

static void test_no_room_at_all(void) {
    const task_t full[] = {{500, 1000, 1000}, {1000, 2000, 2000}}; /* U = 1.0 */
    check_eq((uintmax_t)max_new_task_wcet(full, 2, 4000, 4000), 0u, __LINE__);
}

int main(void) {
    run("new task in the middle", test_new_task_in_the_middle);
    run("new task at the top can starve the others",
        test_new_task_at_the_top_can_starve_the_others);
    run("new task at the bottom", test_new_task_at_the_bottom);
    run("equal deadline goes after the existing task",
        test_equal_deadline_goes_after_the_existing_task);
    run("no room at all", test_no_room_at_all);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Build the combined task array once, with a placeholder for the new task at the right index;
 *    the search changes only its c.
 *
 * 2. Search [0, d] with the invariant "lo passes". mid = lo + (hi - lo + 1) / 2 rounds up, so the
 *    loop always makes progress.
 *
 * 3. 1. Utilisation ignores timing. The new task must fit into the gaps that higher-priority tasks
 *       leave before its deadline, and every lower-priority task must still fit around it; with
 *       non-harmonic periods those gaps are smaller than the average idle time suggests.
 *    2. Measured "worst cases" are optimistic: caches, branch history, inputs that weren't tested,
 *       interrupts during the measurement. Margins of 20 to 50 % over the measured value are
 *       common, plus run-time monitoring (deadline-miss counters, execution-time budgets in the
 *       RTOS) to catch what analysis missed.
 */
