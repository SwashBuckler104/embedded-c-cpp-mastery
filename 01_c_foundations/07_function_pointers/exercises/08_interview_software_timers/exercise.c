/*
 * Exercise 08 - interview (35-45 min) - A software timer service with callbacks
 *
 * "Design a software timer module: many timers, one hardware tick." Every RTOS has one
 * (FreeRTOS software timers, Zephyr k_timer), and bare-metal firmware writes its own. It's a
 * good interview question because it combines callbacks with context, wrapping time arithmetic,
 * and re-entrancy: a callback that stops or restarts timers while the service is iterating.
 *
 *     #define TIMER_MAX 8
 *     typedef void (*timer_cb_t)(void *ctx);
 *
 *     typedef struct {
 *         bool active, periodic;
 *         uint32_t period_ms;
 *         uint32_t start_ms;      // when the current period began
 *         timer_cb_t cb;
 *         void *ctx;
 *     } sw_timer_t;
 *
 *     typedef struct { sw_timer_t t[TIMER_MAX]; } timer_service_t;
 *
 *     void   timers_init(timer_service_t *s);
 *     int    timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
 *                        timer_cb_t cb, void *ctx);          // timer id, or -1 if full or invalid
 *     bool   timer_stop(timer_service_t *s, int id);         // false if id invalid or not active
 *     // runs due callbacks; returns how many
 *     size_t timers_process(timer_service_t *s, uint32_t now_ms);
 *
 * RULES
 *   - A timer is due when now_ms - start_ms >= period_ms, computed in uint32_t, so it works
 *     across the 2^32 ms wrap. period_ms must be at least 1 and below 2^31, and cb must not be
 *     NULL.
 *   - One-shot timers become inactive before their callback runs, so the callback may restart
 *     them (it gets the same or a different id).
 *   - Periodic timers keep their phase: the next period starts at start_ms + period_ms, not at
 *     now_ms, so there is no drift. If processing was late by several periods, the timer fires
 *     once, and the missed periods are skipped (the start advances by whole periods until the
 *     timer is no longer due).
 *   - Callbacks may call timer_stop (on any timer, including their own) and timer_start. A timer
 *     stopped by an earlier callback in the same timers_process call must not fire. A timer
 *     started during processing must not fire in that same call.
 *   - timers_process fires timers in id order.
 *
 *   Expected complexity: O(TIMER_MAX) per call.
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
#include <string.h>

#define TIMER_MAX 8
typedef void (*timer_cb_t)(void *ctx);
typedef struct {
    bool active, periodic;
    uint32_t period_ms;
    uint32_t start_ms;
    timer_cb_t cb;
    void *ctx;
} sw_timer_t;
typedef struct {
    sw_timer_t t[TIMER_MAX];
} timer_service_t;

/* ===================== YOUR CODE ===================== */

void timers_init(timer_service_t *s) { memset(s, 0, sizeof *s); }

int timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
                timer_cb_t cb, void *ctx) {
    /* TODO */
    (void)s;
    (void)now_ms;
    (void)period_ms;
    (void)periodic;
    (void)cb;
    (void)ctx;
    return -1;
}

bool timer_stop(timer_service_t *s, int id) {
    /* TODO */
    (void)s;
    (void)id;
    return false;
}

size_t timers_process(timer_service_t *s, uint32_t now_ms) {
    /* TODO */
    (void)s;
    (void)now_ms;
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

static void count(void *ctx) { (*(int *)ctx)++; }

static void test_one_shot_fires_once(void) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    int id = timer_start(&s, 1000, 50, false, count, &n);
    check(id >= 0, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 1049), 0, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 1050), 1, __LINE__);
    check_eq((uintmax_t)n, 1, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 2000), 0, __LINE__);
    check(!timer_stop(&s, id), __LINE__); /* already inactive */
}

static void test_periodic_keeps_phase_and_skips_missed_periods(void) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    int id = timer_start(&s, 0, 10, true, count, &n);
    if (!check(id >= 0, __LINE__)) return;
    check_eq((uintmax_t)timers_process(&s, 12), 1, __LINE__); /* late by 2 ms */
    check_eq((uintmax_t)s.t[id].start_ms, 10, __LINE__);      /* phase kept: not 12 */
    check_eq((uintmax_t)timers_process(&s, 19), 0, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 20), 1, __LINE__);
    /* late by several periods: fires once */
    check_eq((uintmax_t)timers_process(&s, 75), 1, __LINE__);
    check_eq((uintmax_t)s.t[id].start_ms, 70, __LINE__);
    check_eq((uintmax_t)n, 3, __LINE__);
}

static void test_works_across_the_wrap(void) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    int id = timer_start(&s, 0xFFFFFFF0u, 32, true, count, &n);
    if (!check(id >= 0, __LINE__)) return;
    check_eq((uintmax_t)timers_process(&s, 0xFFFFFFFFu), 0, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 0x0000000Fu), 0, __LINE__); /* 31 ms elapsed */
    check_eq((uintmax_t)timers_process(&s, 0x00000010u), 1, __LINE__); /* 32 ms */
    check_eq((uintmax_t)s.t[id].start_ms, 0x00000010u, __LINE__);
}

static void test_invalid_starts_and_capacity(void) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    check_eq((uintmax_t)timer_start(&s, 0, 0, false, count, &n), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)timer_start(&s, 0, 0x80000000u, false, count, &n), (uintmax_t)(-1),
             __LINE__);
    check_eq((uintmax_t)timer_start(&s, 0, 10, false, NULL, &n), (uintmax_t)(-1), __LINE__);
    for (int i = 0; i < TIMER_MAX; i++) {
        check_eq((uintmax_t)timer_start(&s, 0, 10, false, count, &n), (uintmax_t)i, __LINE__);
    }
    check_eq((uintmax_t)timer_start(&s, 0, 10, false, count, &n), (uintmax_t)(-1), __LINE__);
    check(!timer_stop(&s, -1), __LINE__);
    check(!timer_stop(&s, TIMER_MAX), __LINE__);
    check(timer_stop(&s, 3), __LINE__);
    check_eq((uintmax_t)timer_start(&s, 0, 10, false, count, &n), 3, __LINE__); /* slot reused */
}

/* --- re-entrancy ------------------------------------------------------- */

typedef struct {
    timer_service_t *s;
    int victim;    /* timer to stop, or -1 */
    int restarts;  /* how many times to restart myself */
    int my_id;
    int calls;
    uint32_t now;
} actor_t;

static void stop_other(void *ctx) {
    actor_t *a = ctx;
    a->calls++;
    if (a->victim >= 0) {
        timer_stop(a->s, a->victim);
    }
}

static void restart_self(void *ctx) {
    actor_t *a = ctx;
    a->calls++;
    if (a->restarts > 0) {
        a->restarts--;
        a->my_id = timer_start(a->s, a->now, 5, false, restart_self, a);
    }
}

static void stop_self(void *ctx) {
    actor_t *a = ctx;
    a->calls++;
    timer_stop(a->s, a->my_id);
}

static void test_callback_stops_a_later_timer_due_in_the_same_call(void) {
    timer_service_t s;
    timers_init(&s);
    actor_t killer = {.s = &s, .victim = -1};
    int victim_calls = 0;
    int k = timer_start(&s, 0, 10, false, stop_other, &killer);
    int v = timer_start(&s, 0, 10, false, count, &victim_calls);
    killer.victim = v;
    check(k == 0 && v == 1, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 10), 1, __LINE__);
    check_eq((uintmax_t)killer.calls, 1, __LINE__);
    check_eq((uintmax_t)victim_calls, 0, __LINE__);
}

static void test_one_shot_restarting_itself_does_not_fire_twice_per_call(void) {
    timer_service_t s;
    timers_init(&s);
    actor_t a = {.s = &s, .restarts = 2, .now = 10};
    a.my_id = timer_start(&s, 5, 5, false, restart_self, &a);
    check_eq((uintmax_t)timers_process(&s, 10), 1, __LINE__);
    check_eq((uintmax_t)a.calls, 1, __LINE__);
    check(s.t[a.my_id].active, __LINE__);
    a.now = 15;
    check_eq((uintmax_t)timers_process(&s, 15), 1, __LINE__);
    check_eq((uintmax_t)a.calls, 2, __LINE__);
}

static void test_periodic_timer_stopping_itself(void) {
    timer_service_t s;
    timers_init(&s);
    actor_t a = {.s = &s};
    a.my_id = timer_start(&s, 0, 10, true, stop_self, &a);
    check_eq((uintmax_t)timers_process(&s, 10), 1, __LINE__);
    check(!s.t[a.my_id].active, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 20), 0, __LINE__);
    check_eq((uintmax_t)a.calls, 1, __LINE__);
}

typedef struct {
    timer_service_t *s;
    int victim;
    int *new_timer_calls;
    int new_id;
} reuser_t;

static void count_new(void *ctx) { (*(int *)ctx)++; }

/* Stops `victim`, then starts a new one-shot timer that lands in the freed
 * slot. Its start time (0) makes it due right away at t = 10. */
static void stop_and_reuse(void *ctx) {
    reuser_t *r = ctx;
    timer_stop(r->s, r->victim);
    r->new_id = timer_start(r->s, 0, 5, false, count_new, r->new_timer_calls);
}

static void test_slot_reused_by_a_callback_is_not_mistaken_for_the_old_timer(void) {
    timer_service_t s;
    timers_init(&s);
    int old_calls = 0, new_calls = 0;
    reuser_t r = {.s = &s, .victim = 1, .new_timer_calls = &new_calls, .new_id = -1};
    /* periodic: keeps slot 0 */
    check_eq((uintmax_t)timer_start(&s, 0, 10, true, stop_and_reuse, &r), 0, __LINE__);
    check_eq((uintmax_t)timer_start(&s, 0, 10, false, count, &old_calls), 1, __LINE__);
    check_eq((uintmax_t)timers_process(&s, 10), 1, __LINE__);
    check_eq((uintmax_t)r.new_id, 1, __LINE__);    /* the new timer took slot 1 */
    check_eq((uintmax_t)old_calls, 0, __LINE__);   /* the stopped timer didn't fire */
    check_eq((uintmax_t)new_calls, 0, __LINE__);   /* the new one was started during processing */
    check_eq((uintmax_t)timers_process(&s, 10), 1, __LINE__); /* it fires on the next call */
    check_eq((uintmax_t)new_calls, 1, __LINE__);
}

int main(void) {
    run("one shot fires once", test_one_shot_fires_once);
    run("periodic keeps phase and skips missed periods",
        test_periodic_keeps_phase_and_skips_missed_periods);
    run("works across the wrap", test_works_across_the_wrap);
    run("invalid starts and capacity", test_invalid_starts_and_capacity);
    run("callback stops a later timer due in the same call",
        test_callback_stops_a_later_timer_due_in_the_same_call);
    run("one shot restarting itself does not fire twice per call",
        test_one_shot_restarting_itself_does_not_fire_twice_per_call);
    run("periodic timer stopping itself", test_periodic_timer_stopping_itself);
    run("slot reused by a callback is not mistaken for the old timer",
        test_slot_reused_by_a_callback_is_not_mistaken_for_the_old_timer);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. To stop timers started during processing from firing, take a snapshot first: build a local
 *    bool due[TIMER_MAX] in a first pass, then fire in a second pass. Before each call, re-check
 *    active (an earlier callback may have stopped that timer).
 *
 * 2. A slot freed and immediately reused by a callback could be mistaken for the old timer. Record
 *    the start_ms and cb you saw in the snapshot pass, and fire only if they still match.
 *
 * 3. Catching up a periodic timer: uint32_t missed = (now - start) / period; and then start +=
 *    missed * period; (wrapping arithmetic is fine here). Update the timer before calling the
 *    callback, so a callback that stops its own timer wins.
 *
 * FOLLOW-UP QUESTIONS
 *   - This runs in a task. What changes if timers_process runs in the tick ISR?
 *   - How would a sorted "delta list" make processing O(1) when nothing is due?
 *   - Where does jitter come from, and how big can it get?
 */
