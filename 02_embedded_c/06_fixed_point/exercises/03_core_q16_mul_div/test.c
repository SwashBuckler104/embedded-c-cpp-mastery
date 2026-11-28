#include "api.h"
#include "emb_test.h"

TEST(multiply) {
    CHECK_EQ(q16_mul(Q16(1.5), Q16(2.25)), Q16(3.375));
    CHECK_EQ(q16_mul(Q16(-1.5), Q16(2.25)), Q16(-3.375));
    CHECK_EQ(q16_mul(Q16(0.5), Q16(0.5)), Q16(0.25));
    CHECK_EQ(q16_mul(3, 0x8000), 2);      /* 1.5 LSB rounds up to 2 */
    CHECK_EQ(q16_mul(-3, 0x8000), -1);    /* -1.5 LSB: ties toward +inf */
    CHECK_EQ(q16_mul(1, 1), 0);           /* 2^-32 rounds to 0 */
}

TEST(multiply_saturates) {
    CHECK_EQ(q16_mul(Q16(300.0), Q16(300.0)), INT32_MAX); /* 90000 doesn't fit */
    CHECK_EQ(q16_mul(Q16(-300.0), Q16(300.0)), INT32_MIN);
    CHECK_EQ(q16_mul(INT32_MIN, INT32_MIN), INT32_MAX);
}

TEST(divide) {
    CHECK_EQ(q16_div(Q16(3.375), Q16(1.5)), Q16(2.25));
    CHECK_EQ(q16_div(Q16(1.0), Q16(3.0)), 21845); /* 21845.33 */
    CHECK_EQ(q16_div(Q16(2.0), Q16(3.0)), 43691); /* 43690.67 rounds up */
    CHECK_EQ(q16_div(Q16(-2.0), Q16(3.0)), -43691); /* away from zero */
    CHECK_EQ(q16_div(Q16(-1.0), Q16(-4.0)), Q16(0.25));
    CHECK_EQ(q16_div(1, 2), 32768); /* 2^-16 / 2^-15 = 0.5 */
}

TEST(divide_edge_cases) {
    CHECK_EQ(q16_div(Q16(1000.0), Q16(0.001)), INT32_MAX); /* 1e6 doesn't fit */
    CHECK_EQ(q16_div(Q16(-1000.0), Q16(0.001)), INT32_MIN);
    CHECK_EQ(q16_div(Q16(5.0), 0), INT32_MAX);
    CHECK_EQ(q16_div(Q16(-5.0), 0), INT32_MIN);
    CHECK_EQ(q16_div(0, 0), 0);
    CHECK_EQ(q16_div(INT32_MIN, Q16(1.0)), INT32_MIN);
}
