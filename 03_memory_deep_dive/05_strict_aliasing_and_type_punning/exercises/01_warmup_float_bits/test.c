#include <math.h>

#include "api.h"
#include "emb_test.h"

TEST(known_patterns) {
    CHECK_EQ(f32_to_bits(1.0f), 0x3F800000u);
    CHECK_EQ(f32_to_bits(-2.0f), 0xC0000000u);
    CHECK_EQ(f32_to_bits(0.0f), 0u);
    CHECK_EQ(f64_to_bits(1.0), 0x3FF0000000000000ull);
    CHECK(bits_to_f32(0x40490FDBu) == 3.14159274f);
}

TEST(round_trip_and_special_values) {
    const float vals[] = {0.1f, -123.456f, 1e-40f /* subnormal */, INFINITY};
    for (int i = 0; i < 4; i++) {
        CHECK(bits_to_f32(f32_to_bits(vals[i])) == vals[i]);
    }
    CHECK(isnan(bits_to_f32(0x7FC00000u)));
}

TEST(negate_by_bits) {
    CHECK(f32_negate_bits(1.5f) == -1.5f);
    CHECK_EQ(f32_to_bits(f32_negate_bits(0.0f)), 0x80000000u); /* -0.0 */
    CHECK(signbit(f32_negate_bits(NAN)));
}
