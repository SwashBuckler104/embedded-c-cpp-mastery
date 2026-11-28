#include <float.h>
#include <math.h>

#include "api.h"
#include "emb_test.h"

static f32_class_t ref(float f) {
    switch (fpclassify(f)) {
        case FP_ZERO: return F32_ZERO;
        case FP_SUBNORMAL: return F32_SUBNORMAL;
        case FP_INFINITE: return F32_INFINITE;
        case FP_NAN: return F32_NAN;
        default: return F32_NORMAL;
    }
}

TEST(decompose_known_values) {
    f32_parts_t p = f32_decompose(-6.0f); /* -1.5 * 2^2 */
    CHECK_EQ(p.sign, 1);
    CHECK_EQ(p.exponent, 2);
    CHECK_EQ(p.mantissa, 0x400000u);
    p = f32_decompose(1.0f);
    CHECK_EQ(p.exponent, 0);
    CHECK_EQ(p.mantissa, 0);
    p = f32_decompose(FLT_TRUE_MIN); /* smallest subnormal */
    CHECK_EQ(p.exponent, -126);
    CHECK_EQ(p.mantissa, 1);
}

TEST(classify_matches_math_h) {
    const float vals[] = {0.0f, -0.0f, 1.0f, -FLT_MAX, FLT_MIN, FLT_MIN / 2.0f, FLT_TRUE_MIN,
                          INFINITY, -INFINITY, NAN, 3.14159f};
    for (size_t i = 0; i < sizeof vals / sizeof vals[0]; i++) {
        CHECK_EQ(f32_classify(vals[i]), ref(vals[i]));
    }
}
