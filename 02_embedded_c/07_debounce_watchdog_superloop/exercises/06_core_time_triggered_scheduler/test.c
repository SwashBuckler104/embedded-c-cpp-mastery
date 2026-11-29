#include "api.h"
#include "emb_test.h"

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

TEST(periods_and_offsets) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t fast = {0, 0}, slow = {0, 0};
    CHECK(sched_add(&s, job, &fast, 10, 0));
    CHECK(sched_add(&s, job, &slow, 100, 5));
    run_until(&s, 1000);
    CHECK_EQ(fast.calls, 100);
    CHECK_EQ(slow.calls, 10);
    CHECK_EQ(s.task[0].overruns, 0);
    CHECK_EQ(s.task[1].overruns, 0);
}

TEST(table_order_is_priority_within_a_pass) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t a = {3, 0}, b = {0, 0};
    sched_add(&s, job, &a, 10, 0);
    sched_add(&s, job, &b, 10, 0);
    CHECK_EQ(sched_run_once(&s), 2); /* both due at 0; b runs after a, at t = 3 */
    CHECK_EQ(g_now, 3);
}

TEST(overrun_is_counted_and_missed_slots_are_skipped) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t hog = {35, 0};
    sched_add(&s, job, &hog, 10, 0);
    CHECK_EQ(sched_run_once(&s), 1); /* runs at 0, finishes at 35 */
    CHECK_EQ(s.task[0].overruns, 1);
    CHECK_EQ(s.task[0].next_due, 40); /* slots 10, 20, 30 skipped; phase kept */
    CHECK_EQ(sched_run_once(&s), 0);  /* never runs twice to catch up */
}

TEST(long_task_makes_later_rows_late_but_they_still_run_once) {
    g_now = 0;
    sched_t s;
    sched_init(&s, fake_now);
    job_t hog = {25, 0}, ctrl = {0, 0};
    sched_add(&s, job, &hog, 100, 0);
    sched_add(&s, job, &ctrl, 10, 0);
    CHECK_EQ(sched_run_once(&s), 2);
    CHECK_EQ(ctrl.calls, 1);
    CHECK_EQ(s.task[1].overruns, 1); /* started 25 ms late for a 10 ms period */
}

TEST(rejects_bad_tasks_and_handles_the_wrap) {
    g_now = 0xFFFFFFF0u;
    sched_t s;
    sched_init(&s, fake_now);
    job_t j = {0, 0};
    CHECK(!sched_add(&s, NULL, &j, 10, 0));
    CHECK(!sched_add(&s, job, &j, 0, 0));
    CHECK(sched_add(&s, job, &j, 10, 0));
    run_until(&s, 0x00000050u); /* 0x60 ms across the wrap */
    CHECK_EQ(j.calls, 10);
    for (int i = 1; i < SCHED_MAX; i++) {
        CHECK(sched_add(&s, job, &j, 10, 0));
    }
    CHECK(!sched_add(&s, job, &j, 10, 0));
}
