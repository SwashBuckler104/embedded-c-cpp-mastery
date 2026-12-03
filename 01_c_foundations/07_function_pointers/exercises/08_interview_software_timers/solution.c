/*
 * Solution 08 - A software timer service with callbacks
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void timers_init(timer_service_t *s) { memset(s, 0, sizeof *s); }

int timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
                timer_cb_t cb, void *ctx) {
    if (cb == NULL || period_ms == 0u || period_ms >= 0x80000000u) {
        return -1;
    }
    for (int id = 0; id < TIMER_MAX; id++) {
        if (!s->t[id].active) {
            s->t[id] = (sw_timer_t){.active = true, .periodic = periodic, .period_ms = period_ms,
                                    .start_ms = now_ms, .cb = cb, .ctx = ctx};
            return id;
        }
    }
    return -1;
}

bool timer_stop(timer_service_t *s, int id) {
    if (id < 0 || id >= TIMER_MAX || !s->t[id].active) {
        return false;
    }
    s->t[id].active = false;
    return true;
}

size_t timers_process(timer_service_t *s, uint32_t now_ms) {
    /* Pass 1: snapshot which timers are due right now. Timers started by
     * callbacks during pass 2 are not in the snapshot, so they can't fire. */
    bool due[TIMER_MAX];
    uint32_t seen_start[TIMER_MAX];
    timer_cb_t seen_cb[TIMER_MAX];
    for (int id = 0; id < TIMER_MAX; id++) {
        const sw_timer_t *t = &s->t[id];
        due[id] = t->active && (uint32_t)(now_ms - t->start_ms) >= t->period_ms;
        seen_start[id] = t->start_ms;
        seen_cb[id] = t->cb;
    }
    /* Pass 2: fire. Re-check each one: an earlier callback may have stopped it,
     * or stopped it and reused the slot for a new timer. */
    size_t fired = 0;
    for (int id = 0; id < TIMER_MAX; id++) {
        sw_timer_t *t = &s->t[id];
        if (!due[id] || !t->active || t->start_ms != seen_start[id] || t->cb != seen_cb[id]) {
            continue;
        }
        if (t->periodic) {
            uint32_t missed = (uint32_t)(now_ms - t->start_ms) / t->period_ms; /* >= 1 */
            t->start_ms += missed * t->period_ms; /* keep the phase, skip missed periods */
        } else {
            t->active = false; /* before the callback, so it may restart itself */
        }
        t->cb(t->ctx);
        fired++;
    }
    return fired;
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
