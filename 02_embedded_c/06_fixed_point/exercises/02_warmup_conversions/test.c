#include <math.h>

#include "api.h"
#include "emb_test.h"

TEST(float_to_q15_rounds_and_saturates) {
    CHECK_EQ(float_to_q15(0.0f), 0);
    CHECK_EQ(float_to_q15(0.5f), 16384);
    CHECK_EQ(float_to_q15(-0.5f), (int16_t)-16384);
    CHECK_EQ(float_to_q15(0.1f), 3277); /* 3276.8 rounds up */
    CHECK_EQ(float_to_q15(1.0f), INT16_MAX);
    CHECK_EQ(float_to_q15(-1.0f), INT16_MIN);
    CHECK_EQ(float_to_q15(5.0f), INT16_MAX);
    CHECK_EQ(float_to_q15(-1e30f), INT16_MIN);
    CHECK_EQ(float_to_q15(NAN), 0);
    CHECK(fabsf(q15_to_float(float_to_q15(0.3f)) - 0.3f) < 2e-5f);
}

TEST(float_to_q16) {
    CHECK_EQ(float_to_q16(1.0f), 65536);
    CHECK_EQ(float_to_q16(-2.75f), -180224);
    CHECK_EQ(float_to_q16(0.001f), 66); /* 65.536 rounds to 66 */
    CHECK_EQ(float_to_q16(40000.0f), INT32_MAX);
    CHECK_EQ(float_to_q16(-40000.0f), INT32_MIN);
    CHECK_EQ(float_to_q16(INFINITY), INT32_MAX);
}

TEST(between_q_formats) {
    CHECK_EQ(q15_to_q16(16384), 32768); /* 0.5 */
    CHECK_EQ(q15_to_q16(INT16_MIN), -65536);
    CHECK_EQ(q16_to_q15(32768), 16384);
    CHECK_EQ(q16_to_q15(32769), 16385); /* ties toward +inf */
    CHECK_EQ(q16_to_q15(-32769), (int16_t)-16384);
    CHECK_EQ(q16_to_q15(65536), INT16_MAX); /* 1.0 doesn't fit in Q15 */
    CHECK_EQ(q16_to_q15(-65536), INT16_MIN);
    CHECK_EQ(q16_to_q15(INT32_MAX), INT16_MAX);
}
