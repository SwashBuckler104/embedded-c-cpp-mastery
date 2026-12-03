/*
 * Solution 06 - A time-triggered cooperative scheduler
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void sched_init(sched_t *s, uint32_t (*now_ms)(void)) {
    s->count = 0;
    s->now_ms = now_ms;
}

bool sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms) {
    if (fn == NULL || period_ms == 0u || s->count >= SCHED_MAX) {
        return false;
    }
    s->task[s->count++] = (sched_task_t){fn, ctx, period_ms, s->now_ms() + offset_ms, 0u, 0u};
    return true;
}

static bool reached(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }

size_t sched_run_once(sched_t *s) {
    size_t ran = 0;
    for (size_t i = 0; i < s->count; i++) {
        sched_task_t *t = &s->task[i];
        if (!reached(s->now_ms(), t->next_due)) { /* re-read: earlier tasks took time */
            continue;
        }
        t->fn(t->ctx);
        t->runs++;
        ran++;
        t->next_due += t->period;
        uint32_t after = s->now_ms();
        if (reached(after, t->next_due)) {
            /* Late by a period or more: count it, skip the missed slots, keep the phase. */
            t->overruns++;
            uint32_t behind = after - t->next_due;
            t->next_due += (behind / t->period + 1u) * t->period;
        }
    }
    return ran;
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
