#include "api.h"
#include "emb_test.h"

TEST(div_ceil) {
    CHECK_EQ(div_ceil_u32(0, 64), 0);
    CHECK_EQ(div_ceil_u32(1, 64), 1);
    CHECK_EQ(div_ceil_u32(64, 64), 1);
    CHECK_EQ(div_ceil_u32(65, 64), 2);
    CHECK_EQ(div_ceil_u32(UINT32_MAX, 2), 2147483648u);
    CHECK_EQ(div_ceil_u32(UINT32_MAX, UINT32_MAX), 1);
    CHECK_EQ(div_ceil_u32(UINT32_MAX - 1, UINT32_MAX), 1);
}

TEST(div_round) {
    CHECK_EQ(div_round_u32(7, 2), 4);  /* 3.5 rounds up */
    CHECK_EQ(div_round_u32(5, 3), 2);  /* 1.67 */
    CHECK_EQ(div_round_u32(4, 3), 1);  /* 1.33 */
    CHECK_EQ(div_round_u32(10, 4), 3); /* 2.5 */
    CHECK_EQ(div_round_u32(9, 4), 2);  /* 2.25 */
    CHECK_EQ(div_round_u32(UINT32_MAX, UINT32_MAX), 1);
    CHECK_EQ(div_round_u32(UINT32_MAX, 2), 2147483648u);   /* x.5 rounds up */
    CHECK_EQ(div_round_u32(UINT32_MAX - 1, UINT32_MAX), 1); /* 0.99999 */
    CHECK_EQ(div_round_u32(2147483647u, UINT32_MAX), 0);    /* just under a half */
    CHECK_EQ(div_round_u32(2147483648u, UINT32_MAX), 1);    /* just over a half */
}

TEST(div_floor) {
    CHECK_EQ(div_floor_i32(7, 2), 3);
    CHECK_EQ(div_floor_i32(-7, 2), -4);
    CHECK_EQ(div_floor_i32(7, -2), -4);
    CHECK_EQ(div_floor_i32(-7, -2), 3);
    CHECK_EQ(div_floor_i32(-8, 2), -4);
    CHECK_EQ(div_floor_i32(INT32_MIN, 1), INT32_MIN);
    CHECK_EQ(div_floor_i32(INT32_MIN, 2), -1073741824);
    CHECK_EQ(div_floor_i32(INT32_MAX, -2), -1073741824);
    CHECK_EQ(div_floor_i32(-1, INT32_MAX), -1);
}

TEST(wrap_index_always_in_range) {
    CHECK_EQ(wrap_index(0, 8), 0);
    CHECK_EQ(wrap_index(9, 8), 1);
    CHECK_EQ(wrap_index(-1, 8), 7);
    CHECK_EQ(wrap_index(-3, 8), 5);
    CHECK_EQ(wrap_index(-8, 8), 0);
    CHECK_EQ(wrap_index(-9, 8), 7);
    CHECK_EQ(wrap_index(-7, 3), 2);
    CHECK_EQ(wrap_index(INT32_MIN, 8), 0);
    CHECK_EQ(wrap_index(INT32_MIN, 3), 1); /* -2147483648 = -715827883 * 3 + 1 */
    CHECK_EQ(wrap_index(INT32_MAX, 3), 1);
    CHECK_EQ(wrap_index(-5, UINT32_MAX), UINT32_MAX - 5);
    CHECK_EQ(wrap_index(123, 1), 0);
}
