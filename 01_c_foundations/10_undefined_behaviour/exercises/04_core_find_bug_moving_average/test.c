#include "api.h"
#include "emb_test.h"

TEST(warm_up_phase_uses_count) {
    mavg_t m;
    mavg_init(&m);
    CHECK_EQ(mavg_push(&m, 10), 10);
    CHECK_EQ(mavg_push(&m, 20), 15);
    CHECK_EQ(mavg_push(&m, 30), 20);
}

TEST(long_run_matches_reference) {
    mavg_t m;
    mavg_init(&m);
    int16_t hist[64];
    for (int i = 0; i < 64; i++) {
        hist[i] = (int16_t)((i * 97) % 2001 - 1000);
        const int16_t got = mavg_push(&m, hist[i]);
        const int n = (i + 1 < MAVG_WINDOW) ? i + 1 : MAVG_WINDOW;
        int32_t s = 0;
        for (int k = i - n + 1; k <= i; k++) {
            s += hist[k];
        }
        CHECK_EQ(got, (int16_t)(s / n));
        CHECK(m.next < MAVG_WINDOW);
        CHECK(m.count <= MAVG_WINDOW);
    }
}

TEST(extremes_fit_in_running_sum) {
    mavg_t m;
    mavg_init(&m);
    for (int i = 0; i < 20; i++) {
        CHECK_EQ(mavg_push(&m, INT16_MAX), INT16_MAX);
    }
    for (int i = 0; i < 8; i++) {
        (void)mavg_push(&m, INT16_MIN);
    }
    CHECK_EQ(mavg_push(&m, INT16_MIN), INT16_MIN);
}
