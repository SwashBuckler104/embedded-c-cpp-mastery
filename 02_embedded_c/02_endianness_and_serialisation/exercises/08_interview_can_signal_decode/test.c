#include "api.h"
#include "emb_test.h"

static const uint8_t kFrame[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x88};

TEST(intel_known) {
    CHECK_EQ(can_get_intel(kFrame, 0, 16), 0x0201u);
    CHECK_EQ(can_get_intel(kFrame, 4, 8), 0x20u);
    CHECK_EQ(can_get_intel(kFrame, 56, 8), 0x88u);
    CHECK_EQ(can_get_intel(kFrame, 0, 64), 0x8807060504030201ull);
    CHECK_EQ(can_get_intel(kFrame, 63, 1), 1u);
}

TEST(motorola_known) {
    CHECK_EQ(can_get_motorola(kFrame, 7, 16), 0x0102u);
    CHECK_EQ(can_get_motorola(kFrame, 3, 8), 0x10u);
    CHECK_EQ(can_get_motorola(kFrame, 7, 64), 0x0102030405060788ull);
    CHECK_EQ(can_get_motorola(kFrame, 0, 1), 1u);
    CHECK_EQ(can_get_motorola(kFrame, 63, 1), 1u);
}

TEST(signed_conversion) {
    CHECK_EQ(can_to_signed(0xFFu, 8), -1);
    CHECK_EQ(can_to_signed(0x80u, 8), -128);
    CHECK_EQ(can_to_signed(0x7Fu, 8), 127);
    CHECK_EQ(can_to_signed(0xFFFFFFFFFFFFFFFFull, 64), -1);
    CHECK_EQ(can_to_signed(0x8000000000000000ull, 64), INT64_MIN);
    CHECK_EQ(can_to_signed(0x1F00u, 8), 0); /* bits above length ignored */
    CHECK_EQ(can_to_signed(1u, 1), -1);
}

TEST(round_trip_motorola_signals) {
    /* A 12-bit signal at start bit 15 (byte 1 MSB) spans byte 1 and the top of byte 2. */
    const uint8_t f[8] = {0, 0xAB, 0xC0, 0, 0, 0, 0, 0};
    CHECK_EQ(can_get_motorola(f, 15, 12), 0xABCu);
    CHECK_EQ(can_to_signed(can_get_motorola(f, 15, 12), 12), (int64_t)0xABC - 4096);
}
