#include "api.h"
#include "emb_test.h"

TEST(sign) {
    CHECK_EQ(sign_i32(0), 0);
    CHECK_EQ(sign_i32(42), 1);
    CHECK_EQ(sign_i32(-42), -1);
    CHECK_EQ(sign_i32(INT32_MAX), 1);
    CHECK_EQ(sign_i32(INT32_MIN), -1);
}

TEST(abs_including_int32_min) {
    CHECK_EQ(abs_u32(0), 0);
    CHECK_EQ(abs_u32(5), 5);
    CHECK_EQ(abs_u32(-5), 5);
    CHECK_EQ(abs_u32(INT32_MAX), 2147483647u);
    CHECK_EQ(abs_u32(-INT32_MAX), 2147483647u);
    CHECK_EQ(abs_u32(INT32_MIN), 2147483648u);
}

TEST(clamp) {
    CHECK_EQ(clamp_i32(5, 0, 10), 5);
    CHECK_EQ(clamp_i32(-5, 0, 10), 0);
    CHECK_EQ(clamp_i32(15, 0, 10), 10);
    CHECK_EQ(clamp_i32(INT32_MIN, -100, 100), -100);
    CHECK_EQ(clamp_i32(7, 7, 7), 7);
}

TEST(count_in_range_inclusive) {
    const int16_t v[] = {-300, -100, 0, 99, 100, 101, 2000, INT16_MIN, INT16_MAX};
    CHECK_EQ(count_in_range(v, 9, -100, 100), 4);
    CHECK_EQ(count_in_range(v, 9, INT16_MIN, INT16_MAX), 9);
    CHECK_EQ(count_in_range(v, 9, 101, 101), 1);
    CHECK_EQ(count_in_range(v, 0, -100, 100), 0);
}
