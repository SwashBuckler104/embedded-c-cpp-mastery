#include <stdint.h>

#include "api.h"
#include "emb_test.h"

TEST(avg_u32_small_and_large) {
    CHECK_EQ(avg_u32(2, 4), 3);
    CHECK_EQ(avg_u32(3, 4), 3);
    CHECK_EQ(avg_u32(4, 3), 3);
    CHECK_EQ(avg_u32(UINT32_MAX, UINT32_MAX), UINT32_MAX);
    CHECK_EQ(avg_u32(UINT32_MAX, UINT32_MAX - 1), UINT32_MAX - 1);
    CHECK_EQ(avg_u32(UINT32_MAX, 0), UINT32_MAX / 2);
    CHECK_EQ(avg_u32(0x80000000u, 0x80000002u), 0x80000001u);
}

TEST(midpoint_never_overflows) {
    CHECK_EQ(midpoint(0, 10), 5);
    CHECK_EQ(midpoint(3, 4), 3);
    CHECK_EQ(midpoint(7, 7), 7);
    CHECK_EQ(midpoint(SIZE_MAX - 2, SIZE_MAX), SIZE_MAX - 1);
    CHECK_EQ(midpoint(SIZE_MAX / 2, SIZE_MAX), SIZE_MAX / 2 + SIZE_MAX / 4 + 1);
}

TEST(avg_i32_truncates_toward_zero) {
    CHECK_EQ(avg_i32(3, 4), 3);
    CHECK_EQ(avg_i32(-3, -4), -3);
    CHECK_EQ(avg_i32(-3, -5), -4);
    CHECK_EQ(avg_i32(3, -4), 0);  /* -0.5 truncates to 0 */
    CHECK_EQ(avg_i32(-7, 2), -2); /* -2.5 truncates to -2 */
    CHECK_EQ(avg_i32(0, 0), 0);
}

TEST(avg_i32_extremes) {
    CHECK_EQ(avg_i32(INT32_MAX, INT32_MAX), INT32_MAX);
    CHECK_EQ(avg_i32(INT32_MAX, INT32_MAX - 1), INT32_MAX - 1);
    CHECK_EQ(avg_i32(INT32_MIN, INT32_MIN), INT32_MIN);
    CHECK_EQ(avg_i32(INT32_MIN, INT32_MIN + 1), INT32_MIN + 1); /* -2^31 + 0.5 truncates up */
    CHECK_EQ(avg_i32(INT32_MIN, INT32_MAX), 0);                 /* -0.5 */
    CHECK_EQ(avg_i32(2000000000, 2000000001), 2000000000);
}
