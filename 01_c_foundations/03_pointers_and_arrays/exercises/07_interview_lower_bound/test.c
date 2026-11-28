#include <stddef.h>

#include "api.h"
#include "emb_test.h"

/* Reference: linear scan. */
static const int32_t *ref_lb(const int32_t *f, const int32_t *l, int32_t key) {
    while (f != l && *f < key) {
        f++;
    }
    return f;
}

TEST(lower_bound_basic) {
    const int32_t t[] = {-50, 0, 25, 25, 25, 100, 400};
    const int32_t *end = t + 7;
    CHECK_EQ(lower_bound_i32(t, end, 25) - t, 2);
    CHECK_EQ(lower_bound_i32(t, end, 26) - t, 5);
    CHECK_EQ(lower_bound_i32(t, end, -51) - t, 0);
    CHECK_EQ_PTR(lower_bound_i32(t, end, 401), end);
}

TEST(lower_bound_empty_and_single) {
    const int32_t one[] = {10};
    CHECK_EQ_PTR(lower_bound_i32(one, one, 5), one);
    CHECK_EQ_PTR(lower_bound_i32(one, one + 1, 10), one);
    CHECK_EQ_PTR(lower_bound_i32(one, one + 1, 11), one + 1);
}

TEST(lower_bound_extremes) {
    const int32_t t[] = {INT32_MIN, INT32_MIN, 0, INT32_MAX};
    CHECK_EQ(lower_bound_i32(t, t + 4, INT32_MIN) - t, 0);
    CHECK_EQ(lower_bound_i32(t, t + 4, INT32_MAX) - t, 3);
}

TEST(lower_bound_matches_reference_exhaustively) {
    int32_t t[33];
    for (int32_t len = 0; len <= 33; len++) {
        for (int32_t i = 0; i < len; i++) {
            t[i] = (i / 3) * 4; /* runs of duplicates with gaps */
        }
        for (int32_t key = -2; key < 50; key++) {
            const int32_t *got = lower_bound_i32(t, t + len, key);
            const int32_t *want = ref_lb(t, t + len, key);
            if (got != want) {
                CHECK_EQ(got - t, want - t);
                return;
            }
        }
    }
}
