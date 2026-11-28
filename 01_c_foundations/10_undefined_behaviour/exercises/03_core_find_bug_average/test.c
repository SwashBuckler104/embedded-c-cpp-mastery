#include "api.h"
#include "emb_test.h"

static int32_t ref(int32_t a, int32_t b) { return (int32_t)(((int64_t)a + b) / 2); }

TEST(small_values) {
    CHECK_EQ(avg_i32(10, 20), 15);
    CHECK_EQ(avg_i32(-3, 0), -1); /* truncates toward zero */
    CHECK_EQ(avg_i32(3, 0), 1);
}

TEST(large_values_do_not_overflow) {
    CHECK_EQ(avg_i32(INT32_MAX, INT32_MAX), INT32_MAX);
    CHECK_EQ(avg_i32(INT32_MIN, INT32_MIN), INT32_MIN);
    CHECK_EQ(avg_i32(INT32_MAX, INT32_MIN), ref(INT32_MAX, INT32_MIN));
    CHECK_EQ(avg_i32(1100000000, 1200000000), 1150000000);
}

TEST(edge_sweep) {
    const int32_t edges[] = {INT32_MIN, INT32_MIN + 1, -3, -2, -1, 0, 1, 2, 3,
                             INT32_MAX - 1, INT32_MAX};
    for (size_t i = 0; i < 11; i++) {
        for (size_t j = 0; j < 11; j++) {
            CHECK_EQ(avg_i32(edges[i], edges[j]), ref(edges[i], edges[j]));
        }
    }
}
