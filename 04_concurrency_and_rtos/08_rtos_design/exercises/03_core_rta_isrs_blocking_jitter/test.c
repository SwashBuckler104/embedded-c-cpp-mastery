#include "api.h"
#include "emb_test.h"

static const isr_t kIsrs[] = {
    {20, 500}, /* CAN RX: 20 us, at most every 500 us */
    {5, 100},  /* encoder edge: 5 us, at most every 100 us */
};

TEST(plain_rta_without_overheads) {
    const rt_task_t set[] = {
        {150, 1000, 800, 0, 0},
        {400, 2000, 2000, 100, 50},
        {900, 5000, 4000, 0, 120},
        {1500, 10000, 10000, 0, 0},
    };
    uint32_t r[4];
    CHECK(rta_analyse(NULL, 0, set, 4, 0, r));
    CHECK_EQ(r[0], 150u);
    CHECK_EQ(r[1], 700u);  /* 400 + 50 + 150 = 600, + its own jitter 100 */
    CHECK_EQ(r[2], 1720u);
    CHECK_EQ(r[3], 3800u);
}

TEST(isrs_and_context_switches) {
    const rt_task_t set[] = {
        {150, 1000, 800, 0, 0},
        {400, 2000, 2000, 100, 50},
        {900, 5000, 4000, 0, 120},
        {1500, 10000, 10000, 0, 0},
    };
    uint32_t r[4];
    CHECK(rta_analyse(kIsrs, 2, set, 4, 10, r));
    CHECK_EQ(r[0], 200u); /* 150 + 2*10 + 20 + 2*5 */
    CHECK_EQ(r[1], 820u);
    CHECK_EQ(r[2], 2645u);
    CHECK_EQ(r[3], 5000u);
}

TEST(a_missed_deadline_is_reported) {
    const rt_task_t set[] = {{150, 1000, 800, 0, 0}, {400, 2000, 600, 0, 0}};
    uint32_t r[2];
    CHECK(!rta_analyse(kIsrs, 2, set, 2, 10, r));
    CHECK_EQ(r[0], 200u);
    CHECK_EQ(r[1], UINT32_MAX);
}

TEST(deadline_monotonic_order) {
    rt_task_t set[] = {
        {100, 10000, 10000, 0, 0}, /* a */
        {100, 5000, 2000, 0, 0},   /* b: tight deadline, long period */
        {100, 2000, 2000, 0, 0},   /* c: same deadline as b, comes after it */
        {100, 1000, 1000, 0, 0},   /* d */
    };
    dm_sort(set, 4);
    CHECK_EQ(set[0].d, 1000u);
    CHECK_EQ(set[1].t, 5000u); /* b before c: stable */
    CHECK_EQ(set[2].t, 2000u);
    CHECK_EQ(set[3].d, 10000u);
}

TEST(deadline_monotonic_rescues_a_set_rate_monotonic_fails) {
    /* In rate-monotonic order (by period) the tight-deadline task comes last and misses. */
    rt_task_t set[] = {
        {300, 1000, 1000, 0, 0},
        {300, 2000, 400, 0, 0}, /* deadline 400 us */
    };
    uint32_t r[2];
    CHECK(!rta_analyse(NULL, 0, set, 2, 0, r));
    dm_sort(set, 2);
    CHECK(rta_analyse(NULL, 0, set, 2, 0, r));
    CHECK_EQ(r[0], 300u);
    CHECK_EQ(r[1], 600u);
}
