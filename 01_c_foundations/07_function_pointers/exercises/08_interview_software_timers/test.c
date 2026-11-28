#include "api.h"
#include "emb_test.h"

static void count(void *ctx) { (*(int *)ctx)++; }

TEST(one_shot_fires_once) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    int id = timer_start(&s, 1000, 50, false, count, &n);
    CHECK(id >= 0);
    CHECK_EQ(timers_process(&s, 1049), 0);
    CHECK_EQ(timers_process(&s, 1050), 1);
    CHECK_EQ(n, 1);
    CHECK_EQ(timers_process(&s, 2000), 0);
    CHECK(!timer_stop(&s, id)); /* already inactive */
}

TEST(periodic_keeps_phase_and_skips_missed_periods) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    int id = timer_start(&s, 0, 10, true, count, &n);
    REQUIRE(id >= 0);
    CHECK_EQ(timers_process(&s, 12), 1); /* late by 2 ms */
    CHECK_EQ(s.t[id].start_ms, 10);      /* phase kept: not 12 */
    CHECK_EQ(timers_process(&s, 19), 0);
    CHECK_EQ(timers_process(&s, 20), 1);
    CHECK_EQ(timers_process(&s, 75), 1); /* late by several periods: fires once */
    CHECK_EQ(s.t[id].start_ms, 70);
    CHECK_EQ(n, 3);
}

TEST(works_across_the_wrap) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    int id = timer_start(&s, 0xFFFFFFF0u, 32, true, count, &n);
    REQUIRE(id >= 0);
    CHECK_EQ(timers_process(&s, 0xFFFFFFFFu), 0);
    CHECK_EQ(timers_process(&s, 0x0000000Fu), 0); /* 31 ms elapsed */
    CHECK_EQ(timers_process(&s, 0x00000010u), 1); /* 32 ms */
    CHECK_EQ(s.t[id].start_ms, 0x00000010u);
}

TEST(invalid_starts_and_capacity) {
    timer_service_t s;
    timers_init(&s);
    int n = 0;
    CHECK_EQ(timer_start(&s, 0, 0, false, count, &n), -1);
    CHECK_EQ(timer_start(&s, 0, 0x80000000u, false, count, &n), -1);
    CHECK_EQ(timer_start(&s, 0, 10, false, NULL, &n), -1);
    for (int i = 0; i < TIMER_MAX; i++) {
        CHECK_EQ(timer_start(&s, 0, 10, false, count, &n), i);
    }
    CHECK_EQ(timer_start(&s, 0, 10, false, count, &n), -1);
    CHECK(!timer_stop(&s, -1));
    CHECK(!timer_stop(&s, TIMER_MAX));
    CHECK(timer_stop(&s, 3));
    CHECK_EQ(timer_start(&s, 0, 10, false, count, &n), 3); /* slot reused */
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

TEST(callback_stops_a_later_timer_due_in_the_same_call) {
    timer_service_t s;
    timers_init(&s);
    actor_t killer = {.s = &s, .victim = -1};
    int victim_calls = 0;
    int k = timer_start(&s, 0, 10, false, stop_other, &killer);
    int v = timer_start(&s, 0, 10, false, count, &victim_calls);
    killer.victim = v;
    CHECK(k == 0 && v == 1);
    CHECK_EQ(timers_process(&s, 10), 1);
    CHECK_EQ(killer.calls, 1);
    CHECK_EQ(victim_calls, 0);
}

TEST(one_shot_restarting_itself_does_not_fire_twice_per_call) {
    timer_service_t s;
    timers_init(&s);
    actor_t a = {.s = &s, .restarts = 2, .now = 10};
    a.my_id = timer_start(&s, 5, 5, false, restart_self, &a);
    CHECK_EQ(timers_process(&s, 10), 1);
    CHECK_EQ(a.calls, 1);
    CHECK(s.t[a.my_id].active);
    a.now = 15;
    CHECK_EQ(timers_process(&s, 15), 1);
    CHECK_EQ(a.calls, 2);
}

TEST(periodic_timer_stopping_itself) {
    timer_service_t s;
    timers_init(&s);
    actor_t a = {.s = &s};
    a.my_id = timer_start(&s, 0, 10, true, stop_self, &a);
    CHECK_EQ(timers_process(&s, 10), 1);
    CHECK(!s.t[a.my_id].active);
    CHECK_EQ(timers_process(&s, 20), 0);
    CHECK_EQ(a.calls, 1);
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

TEST(slot_reused_by_a_callback_is_not_mistaken_for_the_old_timer) {
    timer_service_t s;
    timers_init(&s);
    int old_calls = 0, new_calls = 0;
    reuser_t r = {.s = &s, .victim = 1, .new_timer_calls = &new_calls, .new_id = -1};
    CHECK_EQ(timer_start(&s, 0, 10, true, stop_and_reuse, &r), 0); /* periodic: keeps slot 0 */
    CHECK_EQ(timer_start(&s, 0, 10, false, count, &old_calls), 1);
    CHECK_EQ(timers_process(&s, 10), 1);
    CHECK_EQ(r.new_id, 1);    /* the new timer took slot 1 */
    CHECK_EQ(old_calls, 0);   /* the stopped timer didn't fire */
    CHECK_EQ(new_calls, 0);   /* the new one was started during processing */
    CHECK_EQ(timers_process(&s, 10), 1); /* it fires on the next call */
    CHECK_EQ(new_calls, 1);
}
