/*
 * Exercise 04 - core (30 min) - A time-triggered cooperative scheduler
 *
 * Many small products have no RTOS: a timer interrupt increments a tick counter, and the main
 * loop runs each task whose period has elapsed. Tasks are short and never block, so they run to
 * completion, cooperatively. This is the classic super-loop scheduler, and it must keep working
 * when the tick counter wraps.
 *
 *     #define SCHED_MAX_TASKS 8
 *     typedef void (*task_fn)(void *ctx);
 *     typedef struct {
 *         task_fn fn; void *ctx;
 *         uint32_t period;     // ticks; 0 = one-shot
 *         uint32_t next_run;   // absolute tick of the next run
 *         bool active;
 *     } sched_task_t;
 *     typedef struct { sched_task_t tasks[SCHED_MAX_TASKS]; uint32_t now; } scheduler_t;
 *
 *     void sched_init(scheduler_t *s, uint32_t start_tick);
 *     // First run at now + first_delay. false if the table is full.
 *     bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay);
 *     void sched_tick(scheduler_t *s);           // from the timer ISR: now++
 *     void sched_run_pending(scheduler_t *s);    // from the main loop
 *
 * RULES
 *   - A task is due when now has reached next_run. Compare wrap-safely: (int32_t)(now - next_run)
 *     >= 0, or the unsigned equivalent from exercise 01.
 *   - Periodic tasks reschedule with next_run += period (fixed rate, no drift), not next_run =
 *     now + period. One-shots deactivate after running.
 *   - No heap.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

void sched_init(scheduler_t *s, uint32_t start_tick) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        s->tasks[i].active = false;
    }
    s->now = start_tick;
}

bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay) {
    (void)s;
    (void)fn;
    (void)ctx;
    (void)period;
    (void)first_delay;
    return false; /* TODO */
}

void sched_tick(scheduler_t *s) { s->now++; }

void sched_run_pending(scheduler_t *s) { (void)s; /* TODO */ }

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

/*
 * HINTS (read one at a time)
 *
 * 1. sched_add finds the first inactive slot and fills it with next_run = now + first_delay.
 *
 * 2. sched_run_pending loops over the slots: if (active && due) { fn(ctx); reschedule or
 *    deactivate; }.
 *
 * 3. With next_run = now + period, one late run_pending shifts every future run. With += period,
 *    the task catches up. Which do you want for a 100 Hz sensor read? For a 1 s watchdog kick?
 *
 * FOLLOW-UP QUESTIONS
 *   - What happens if a task takes longer than the tick? (The other tasks' latency grows. That's
 *     the cost of cooperation. An RTOS preempts instead.)
 *   - How would you make sched_tick and sched_run_pending safe if now were 64 bits on a 32-bit
 *     MCU?
 */
