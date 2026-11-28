#include "api.h"
#include "emb_test.h"

TEST(bound_values) {
    CHECK_NEAR(rm_bound(1), 1.0, 1e-9);
    CHECK_NEAR(rm_bound(2), 0.828427, 1e-5);
    CHECK_NEAR(rm_bound(3), 0.779763, 1e-5);
    CHECK(rm_bound(100) > 0.693 && rm_bound(100) < 0.7);
}

TEST(classic_three_task_set) {
    /* given out of order on purpose: the function sorts by period */
    rt_task_t t[3] = {{100, 20}, {50, 12}, {200, 40}};
    uint32_t r[3];
    CHECK_NEAR(rm_utilisation(t, 3), 0.64, 1e-9);
    CHECK(rm_response_times(t, 3, r));
    CHECK_EQ(t[0].period, 50u);
    CHECK_EQ(r[0], 12u);
    CHECK_EQ(r[1], 32u);  /* 20 + 12 */
    CHECK_EQ(r[2], 84u);  /* R: 40 -> 40+12+20 = 72 -> 40+24+20 = 84 -> 84 (converged) */
}

TEST(fails_the_bound_but_passes_rta) {
    /* harmonic periods schedule up to U = 1 under RM */
    rt_task_t t[3] = {{10, 5}, {20, 5}, {40, 10}};
    uint32_t r[3];
    CHECK_NEAR(rm_utilisation(t, 3), 1.0, 1e-9);
    CHECK(rm_utilisation(t, 3) > rm_bound(3));
    CHECK(rm_response_times(t, 3, r));
    CHECK_EQ(r[2], 40u);
}

TEST(unschedulable_set) {
    rt_task_t t[2] = {{10, 6}, {15, 6}};
    uint32_t r[2];
    CHECK(!rm_response_times(t, 2, r));
    CHECK_EQ(r[0], 6u);
    CHECK_EQ(r[1], UINT32_MAX);
}
