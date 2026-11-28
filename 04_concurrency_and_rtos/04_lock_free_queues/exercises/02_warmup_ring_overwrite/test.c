#include "api.h"
#include "emb_test.h"

TEST(partial_fill_in_order) {
    history_t h;
    hist_init(&h);
    hist_push(&h, 1);
    hist_push(&h, 2);
    hist_push(&h, 3);
    int32_t out[HIST_CAP];
    CHECK_EQ(hist_snapshot(&h, out), 3);
    CHECK_EQ(out[0], 1);
    CHECK_EQ(out[2], 3);
}

TEST(overwrites_oldest) {
    history_t h;
    hist_init(&h);
    for (int32_t i = 1; i <= 20; i++) {
        hist_push(&h, i);
    }
    CHECK_EQ(hist_count(&h), HIST_CAP);
    int32_t out[HIST_CAP];
    CHECK_EQ(hist_snapshot(&h, out), HIST_CAP);
    for (unsigned i = 0; i < HIST_CAP; i++) {
        CHECK_EQ(out[i], 13 + (int32_t)i); /* the last 8 values, oldest first */
    }
}

TEST(empty) {
    history_t h;
    hist_init(&h);
    int32_t out[HIST_CAP];
    CHECK_EQ(hist_snapshot(&h, out), 0);
}
