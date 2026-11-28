#include <math.h>

#include "api.h"
#include "emb_test.h"

static int16_t conv(float in, conv_status_t expect_status) {
    int16_t v = 12345;
    conv_status_t s = float_to_i16(in, &v);
    CHECK_EQ(s, expect_status);
    return v;
}

TEST(in_range_rounds_to_nearest) {
    CHECK_EQ(conv(0.0f, CONV_OK), 0);
    CHECK_EQ(conv(1.4f, CONV_OK), 1);
    CHECK_EQ(conv(1.5f, CONV_OK), 2);
    CHECK_EQ(conv(-1.5f, CONV_OK), (int16_t)-2);
    CHECK_EQ(conv(-2.6f, CONV_OK), (int16_t)-3);
    CHECK_EQ(conv(1500.2f, CONV_OK), 1500);
}

TEST(limits_are_exact) {
    CHECK_EQ(conv(32767.0f, CONV_OK), INT16_MAX);
    CHECK_EQ(conv(32767.4f, CONV_OK), INT16_MAX);
    CHECK_EQ(conv(-32768.0f, CONV_OK), INT16_MIN);
    CHECK_EQ(conv(-32768.4f, CONV_OK), INT16_MIN);
}

TEST(out_of_range_clamps) {
    CHECK_EQ(conv(32767.6f, CONV_CLAMPED), INT16_MAX);
    CHECK_EQ(conv(1e9f, CONV_CLAMPED), INT16_MAX);
    CHECK_EQ(conv(-32768.6f, CONV_CLAMPED), INT16_MIN);
    CHECK_EQ(conv(-1e30f, CONV_CLAMPED), INT16_MIN);
    CHECK_EQ(conv(INFINITY, CONV_CLAMPED), INT16_MAX);
    CHECK_EQ(conv(-INFINITY, CONV_CLAMPED), INT16_MIN);
}

TEST(nan_gives_zero) {
    CHECK_EQ(conv(NAN, CONV_NAN), 0);
    CHECK_EQ(conv(-NAN, CONV_NAN), 0);
}
