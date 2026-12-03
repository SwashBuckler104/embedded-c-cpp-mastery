/*
 * Exercise 06 - core (30-40 min) - A time-triggered cooperative scheduler
 *
 * Between a bare super-loop and an RTOS sits the cooperative scheduler: a table of tasks with
 * periods and offsets, run to completion from the main loop in table order (earlier rows have
 * priority). It's deterministic, has no context switches, and needs only one stack. Its
 * weakness is that a task that runs too long delays everyone, so the scheduler must detect
 * overruns and must not try to "catch up" by running a late task many times in a row.
 *
 *     typedef void (*task_fn)(void *ctx);
 *
 *     void   sched_init(sched_t *s, uint32_t (*now_ms)(void));
 *     bool   sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms);
 *     // one main-loop pass: run due tasks; returns how many ran
 *     size_t sched_run_once(sched_t *s);
 *
 * RULES
 *   - A task is due when now - next_due is "non-negative" in wrap-safe arithmetic ((int32_t)(now
 *     - next_due) >= 0). The first due time is now + offset at sched_add.
 *   - Due tasks run in table order, at most once each per pass. Read the time again before each
 *     task, because earlier tasks take time.
 *   - After a task runs, next_due += period. If that's still not in the future (the task ran late
 *     by more than a period, or took longer than its period), count one overrun for it and skip
 *     the missed slots: advance next_due by whole periods until it's in the future. Never run a
 *     task twice in one pass to catch up.
 *   - sched_add fails for a period of 0, a NULL function, or a full table (SCHED_MAX).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define SCHED_MAX 8
typedef void (*task_fn)(void *ctx);
typedef struct {
    task_fn fn;
    void *ctx;
    uint32_t period;
    uint32_t next_due;
    uint32_t runs;
    uint32_t overruns;
} sched_task_t;
typedef struct {
    sched_task_t task[SCHED_MAX];
    size_t count;
    uint32_t (*now_ms)(void);
} sched_t;

/* ===================== YOUR CODE ===================== */

void sched_init(sched_t *s, uint32_t (*now_ms)(void)) {
    s->count = 0;
    s->now_ms = now_ms;
}

bool sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms) {
    /* TODO */
    (void)s;
    (void)fn;
    (void)ctx;
    (void)period_ms;
    (void)offset_ms;
    return false;
}

size_t sched_run_once(sched_t *s) {
    /* TODO */
    (void)s;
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

static uint32_t g_now;
static uint32_t fake_now(void) { return g_now; }

typedef struct {
    uint32_t cost_ms; /* simulated execution time */
    unsigned calls;
} job_t;

static void job(void *ctx) {
    job_t *j = ctx;
    j->calls++;
    g_now += j->cost_ms;
}

static void run_until(sched_t *s, uint32_t end) {
    while ((int32_t)(end - g_now) > 0) {
        sched_run_once(s);
        g_now++; /* idle time between passes */
    }
}

static void test_periods_and_offsets(void) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t fast = {0, 0}, slow = {0, 0};
    check(sched_add(&s, job, &fast, 10, 0), __LINE__);
    check(sched_add(&s, job, &slow, 100, 5), __LINE__);
    run_until(&s, 1000);
    check_eq((uintmax_t)fast.calls, 100, __LINE__);
    check_eq((uintmax_t)slow.calls, 10, __LINE__);
    check_eq((uintmax_t)s.task[0].overruns, 0, __LINE__);
    check_eq((uintmax_t)s.task[1].overruns, 0, __LINE__);
}

static void test_table_order_is_priority_within_a_pass(void) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t a = {3, 0}, b = {0, 0};
    sched_add(&s, job, &a, 10, 0);
    sched_add(&s, job, &b, 10, 0);
    /* both due at 0; b runs after a, at t = 3 */
    check_eq((uintmax_t)sched_run_once(&s), 2, __LINE__);
    check_eq((uintmax_t)g_now, 3, __LINE__);
}

static void test_overrun_is_counted_and_missed_slots_are_skipped(void) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t hog = {35, 0};
    sched_add(&s, job, &hog, 10, 0);
    check_eq((uintmax_t)sched_run_once(&s), 1, __LINE__); /* runs at 0, finishes at 35 */
    check_eq((uintmax_t)s.task[0].overruns, 1, __LINE__);
    /* slots 10, 20, 30 skipped; phase kept */
    check_eq((uintmax_t)s.task[0].next_due, 40, __LINE__);
    check_eq((uintmax_t)sched_run_once(&s), 0, __LINE__);  /* never runs twice to catch up */
}

static void test_long_task_makes_later_rows_late_but_they_still_run_once(void) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t hog = {25, 0}, ctrl = {0, 0};
    sched_add(&s, job, &hog, 100, 0);
    sched_add(&s, job, &ctrl, 10, 0);
    check_eq((uintmax_t)sched_run_once(&s), 2, __LINE__);
    check_eq((uintmax_t)ctrl.calls, 1, __LINE__);
    /* started 25 ms late for a 10 ms period */
    check_eq((uintmax_t)s.task[1].overruns, 1, __LINE__);
}

static void test_rejects_bad_tasks_and_handles_the_wrap(void) {
    g_now = 0xFFFFFFF0u;
    sched_t s;
    sched_init(&s, fake_now);
    job_t j = {0, 0};
    check(!sched_add(&s, NULL, &j, 10, 0), __LINE__);
    check(!sched_add(&s, job, &j, 0, 0), __LINE__);
    check(sched_add(&s, job, &j, 10, 0), __LINE__);
    run_until(&s, 0x00000050u); /* 0x60 ms across the wrap */
    check_eq((uintmax_t)j.calls, 10, __LINE__);
    for (int i = 1; i < SCHED_MAX; i++) {
        check(sched_add(&s, job, &j, 10, 0), __LINE__);
    }
    check(!sched_add(&s, job, &j, 10, 0), __LINE__);
}

int main(void) {
    run("periods and offsets", test_periods_and_offsets);
    run("table order is priority within a pass", test_table_order_is_priority_within_a_pass);
    run("overrun is counted and missed slots are skipped",
        test_overrun_is_counted_and_missed_slots_are_skipped);
    run("long task makes later rows late but they still run once",
        test_long_task_makes_later_rows_late_but_they_still_run_once);
    run("rejects bad tasks and handles the wrap", test_rejects_bad_tasks_and_handles_the_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Per task, store fn, ctx, period, next_due, runs and overruns.
 *
 * 2. After running: next_due += period; then if ((int32_t)(now_after - next_due) >= 0) {
 *    overruns++; uint32_t behind = now_after - next_due; next_due += (behind / period + 1) *
 *    period; }.
 *
 * 3. The checks's tasks advance the fake clock to simulate execution time, so a long task really
 *    does make the following tasks late.
 */
