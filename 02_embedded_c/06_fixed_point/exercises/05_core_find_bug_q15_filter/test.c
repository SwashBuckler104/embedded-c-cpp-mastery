#include "api.h"
#include "emb_test.h"

TEST(q15_multiply) {
    CHECK_EQ(q15_mul(16384, 16384), 8192);           /* 0.5 * 0.5 */
    CHECK_EQ(q15_mul(32767, 16384), 16384);          /* ~1.0 * 0.5 */
    CHECK_EQ(q15_mul(-16384, 16384), (int16_t)-8192);
    CHECK_EQ(q15_mul(INT16_MIN, INT16_MIN), INT16_MAX); /* +1.0 saturates */
}

TEST(alpha_one_follows_the_input) {
    int16_t y = 0;
    for (int i = 0; i < 5; i++) {
        lowpass_q15(&y, 20000, 0x7FFF);
    }
    CHECK(y >= 19998 && y <= 20000);
}

TEST(settles_to_the_input) {
    int16_t y = 0;
    for (int i = 0; i < 200; i++) {
        lowpass_q15(&y, 10000, 4096); /* alpha = 0.125 */
    }
    CHECK(y >= 9990 && y <= 10000);
}

TEST(full_scale_swings_dont_wrap) {
    int16_t y = 30000;
    int16_t out = lowpass_q15(&y, -30000, 0x7FFF); /* difference -60000 */
    CHECK(out < -29000);
    y = -32768;
    out = lowpass_q15(&y, 32767, 0x4000);
    CHECK(out > -10 && out < 10); /* halfway between the extremes */
}
