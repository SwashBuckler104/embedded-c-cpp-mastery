#include "api.h"
#include "emb_test.h"

TEST(u16_normal_and_clamped) {
    CHECK_EQ(sat_add_u16(1000, 2000), 3000);
    CHECK_EQ(sat_add_u16(65535, 0), 65535);
    CHECK_EQ(sat_add_u16(65535, 1), 65535);
    CHECK_EQ(sat_add_u16(40000, 40000), 65535);
    CHECK_EQ(sat_add_u16(0, 0), 0);
}

TEST(i16_both_directions) {
    CHECK_EQ(sat_add_i16(100, -300), (int16_t)-200);
    CHECK_EQ(sat_add_i16(INT16_MAX, 1), INT16_MAX);
    CHECK_EQ(sat_add_i16(30000, 30000), INT16_MAX);
    CHECK_EQ(sat_add_i16(INT16_MIN, -1), INT16_MIN);
    CHECK_EQ(sat_add_i16(-30000, -30000), INT16_MIN);
    CHECK_EQ(sat_add_i16(INT16_MAX, INT16_MIN), (int16_t)-1);
}

TEST(i32_normal) {
    CHECK_EQ(sat_add_i32(5, 7), 12);
    CHECK_EQ(sat_add_i32(-5, 7), 2);
    CHECK_EQ(sat_add_i32(INT32_MAX, INT32_MIN), -1);
    CHECK_EQ(sat_add_i32(INT32_MAX - 10, 10), INT32_MAX);
    CHECK_EQ(sat_add_i32(INT32_MIN + 10, -10), INT32_MIN);
}

TEST(i32_clamps_without_overflow) {
    /* UBSan reports any signed overflow on these as a runtime error. */
    CHECK_EQ(sat_add_i32(INT32_MAX, 1), INT32_MAX);
    CHECK_EQ(sat_add_i32(INT32_MAX, INT32_MAX), INT32_MAX);
    CHECK_EQ(sat_add_i32(INT32_MIN, -1), INT32_MIN);
    CHECK_EQ(sat_add_i32(INT32_MIN, INT32_MIN), INT32_MIN);
    CHECK_EQ(sat_add_i32(2000000000, 2000000000), INT32_MAX);
}
