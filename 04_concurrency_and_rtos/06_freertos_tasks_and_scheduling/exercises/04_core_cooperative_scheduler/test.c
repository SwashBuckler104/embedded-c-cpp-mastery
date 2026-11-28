#include "api.h"
#include "emb_test.h"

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

TEST(rates_and_one_shot) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0);
    CHECK(sched_add(&s, blink, &c, 500, 0));
    CHECK(sched_add(&s, sensor, &c, 100, 10));
    CHECK(sched_add(&s, once, &c, 0, 50));
    simulate(&s, 1000);
    CHECK_EQ(c.blink, 2);   /* t = 0, 500 */
    CHECK_EQ(c.sensor, 10); /* t = 10, 110, ..., 910 */
    CHECK_EQ(c.once, 1);
}

TEST(fixed_rate_catches_up_after_a_stall) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0);
    CHECK(sched_add(&s, sensor, &c, 10, 0));
    for (uint32_t i = 0; i < 35; i++) {
        sched_tick(&s); /* main loop stalled for 35 ms */
    }
    for (int k = 0; k < 4; k++) {
        sched_run_pending(&s); /* runs due at 0, 10, 20, 30: catches up */
    }
    CHECK_EQ(c.sensor, 4);
    sched_run_pending(&s);
    CHECK_EQ(c.sensor, 4); /* next is at 40, not due yet */
}

TEST(survives_tick_wraparound) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0xFFFFFFF0u);
    CHECK(sched_add(&s, sensor, &c, 10, 0));
    simulate(&s, 40);
    CHECK_EQ(c.sensor, 4); /* keeps running across 0xFFFFFFFF -> 0 */
}

TEST(table_full) {
    scheduler_t s;
    counters_t c = {0, 0, 0};
    sched_init(&s, 0);
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        CHECK(sched_add(&s, blink, &c, 1, 0));
    }
    CHECK(!sched_add(&s, blink, &c, 1, 0));
}
