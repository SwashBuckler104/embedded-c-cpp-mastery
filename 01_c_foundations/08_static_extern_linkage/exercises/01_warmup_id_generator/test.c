#include "api.h"
#include "emb_test.h"

TEST(sequence_starts_at_one) {
    reset_ids();
    CHECK_EQ(next_id(), 1);
    CHECK_EQ(next_id(), 2);
    CHECK_EQ(next_id(), 3);
}

TEST(reset_restarts) {
    reset_ids();
    next_id();
    next_id();
    reset_ids();
    CHECK_EQ(next_id(), 1);
}

TEST(wraps_skipping_zero) {
    ids_set_last_for_test(UINT32_MAX - 1u);
    CHECK_EQ(next_id(), UINT32_MAX);
    CHECK_EQ(next_id(), 1);
    CHECK_EQ(next_id(), 2);
}
