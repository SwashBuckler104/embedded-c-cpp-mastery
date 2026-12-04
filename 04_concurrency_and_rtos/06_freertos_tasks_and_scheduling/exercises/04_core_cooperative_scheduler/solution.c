/*
 * Solution 04 - A time-triggered cooperative scheduler
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SCHED_MAX_TASKS 8
typedef void (*task_fn)(void *ctx);
typedef struct {
    task_fn fn;
    void *ctx;
    uint32_t period;
    uint32_t next_run;
    bool active;
} sched_task_t;
typedef struct {
    sched_task_t tasks[SCHED_MAX_TASKS];
    uint32_t now;
} scheduler_t;

/* ===================== SOLUTION ===================== */

void sched_init(scheduler_t *s, uint32_t start_tick) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        s->tasks[i].active = false;
    }
    s->now = start_tick;
}

bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        sched_task_t *t = &s->tasks[i];
        if (!t->active) {
            t->fn = fn;
            t->ctx = ctx;
            t->period = period;
            t->next_run = s->now + first_delay;
            t->active = true;
            return true;
        }
    }
    return false; /* fixed table: no heap */
}

void sched_tick(scheduler_t *s) { s->now++; }

static bool due(uint32_t now, uint32_t next_run) {
    return (uint32_t)(now - next_run) < 0x80000000u; /* now - next_run >= 0, wrap-safe */
}

void sched_run_pending(scheduler_t *s) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        sched_task_t *t = &s->tasks[i];
        if (t->active && due(s->now, t->next_run)) {
            t->fn(t->ctx);
            if (t->period == 0u) {
                t->active = false;          /* one-shot */
            } else {
                t->next_run += t->period;   /* fixed rate: no drift */
            }
        }
    }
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

typedef struct {
    uint32_t blink, sensor, once;
} counters_t;

static void blink(void *c) { ((counters_t *)c)->blink++; }
static void sensor(void *c) { ((counters_t *)c)->sensor++; }
static void once(void *c) { ((counters_t *)c)->once++; }

static void simulate(scheduler_t *s, uint32_t ms) {
    for (uint32_t i = 0; i < ms; i++) {
        sched_run_pending(s);
        sched_tick(s);
    }
}

static void test_rates_and_one_shot(void) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0);
    check(sched_add(&s, blink, &c, 500, 0), __LINE__);
    check(sched_add(&s, sensor, &c, 100, 10), __LINE__);
    check(sched_add(&s, once, &c, 0, 50), __LINE__);
    simulate(&s, 1000);
    check_eq((uintmax_t)c.blink, 2, __LINE__);   /* t = 0, 500 */
    check_eq((uintmax_t)c.sensor, 10, __LINE__); /* t = 10, 110, ..., 910 */
    check_eq((uintmax_t)c.once, 1, __LINE__);
}

static void test_fixed_rate_catches_up_after_a_stall(void) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0);
    check(sched_add(&s, sensor, &c, 10, 0), __LINE__);
    for (uint32_t i = 0; i < 35; i++) {
        sched_tick(&s); /* main loop stalled for 35 ms */
    }
    for (int k = 0; k < 4; k++) {
        sched_run_pending(&s); /* runs due at 0, 10, 20, 30: catches up */
    }
    check_eq((uintmax_t)c.sensor, 4, __LINE__);
    sched_run_pending(&s);
    check_eq((uintmax_t)c.sensor, 4, __LINE__); /* next is at 40, not due yet */
}

static void test_survives_tick_wraparound(void) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0xFFFFFFF0u);
    check(sched_add(&s, sensor, &c, 10, 0), __LINE__);
    simulate(&s, 40);
    check_eq((uintmax_t)c.sensor, 4, __LINE__); /* keeps running across 0xFFFFFFFF -> 0 */
}

static void test_table_full(void) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0);
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        check(sched_add(&s, blink, &c, 1, 0), __LINE__);
    }
    check(!sched_add(&s, blink, &c, 1, 0), __LINE__);
}

int main(void) {
    run("rates and one shot", test_rates_and_one_shot);
    run("fixed rate catches up after a stall", test_fixed_rate_catches_up_after_a_stall);
    run("survives tick wraparound", test_survives_tick_wraparound);
    run("table full", test_table_full);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
