#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(max_of_ints_and_promoted_types) {
    CHECK_EQ(max_of(1, -5), -5);
    CHECK_EQ(max_of(4, 3, 9, -2, 7), 9);
    const char c = 100;
    const short s = -300;
    const int8_t i8 = 127;
    CHECK_EQ(max_of(3, c, s, i8), 127); /* all arrive as int */
}

TEST(sentinel_terminated) {
    CHECK_EQ(sum_until_zero(0), 0);
    CHECK_EQ(sum_until_zero(5, 0), 5);
    CHECK_EQ(sum_until_zero(1, 2, 3, 4, 0, 99), 10); /* stops at the sentinel */
}

TEST(floats_arrive_as_doubles) {
    const float a = 1.25f, b = 2.75f;
    CHECK_NEAR(mean_of(2, a, b), 2.0, 1e-12);
    CHECK_NEAR(mean_of(3, 1.0, 2.0, 6.0), 3.0, 1e-12);
    CHECK_NEAR(mean_of(0), 0.0, 0.0);
}

TEST(two_walks_with_va_copy) {
    int lo = 0, hi = 0;
    min_max(&lo, &hi, 5, 4, -8, 15, 0, 3);
    CHECK_EQ(lo, -8);
    CHECK_EQ(hi, 15);
    min_max(&lo, &hi, 1, 42);
    CHECK_EQ(lo, 42);
    CHECK_EQ(hi, 42);
}
