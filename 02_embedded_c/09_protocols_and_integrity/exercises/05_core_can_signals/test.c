#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static const uint8_t kFrame[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};

TEST(intel_signals) {
    const uint8_t d[8] = {0x34, 0x12, 0, 0, 0, 0, 0, 0};
    CHECK_EQ(can_get(d, &(can_signal_t){0, 16, false, false}), 0x1234);
    const uint8_t n[8] = {0xC0, 0xAB, 0, 0, 0, 0, 0, 0};
    CHECK_EQ(can_get(n, &(can_signal_t){4, 12, false, false}), 0xABC);
    CHECK_EQ(can_get(kFrame, &(can_signal_t){13, 10, false, false}), 0x229);
    CHECK_EQ(can_get(kFrame, &(can_signal_t){0, 64, false, false}), (int64_t)0xEFCDAB8967452301ull);
}

TEST(motorola_signals) {
    const uint8_t d[8] = {0x12, 0x34, 0, 0, 0, 0, 0, 0};
    CHECK_EQ(can_get(d, &(can_signal_t){7, 16, true, false}), 0x1234);
    const uint8_t n[8] = {0x0A, 0xBC, 0, 0, 0, 0, 0, 0};
    CHECK_EQ(can_get(n, &(can_signal_t){3, 12, true, false}), 0xABC);
    CHECK_EQ(can_get(kFrame, &(can_signal_t){13, 10, true, false}), 0x234); /* crosses bytes 1-2 */
    CHECK_EQ(can_get(kFrame, &(can_signal_t){7, 64, true, false}), 0x0123456789ABCDEF);
}

TEST(signed_signals) {
    const uint8_t d[8] = {0, 0xFE, 0, 0, 0, 0, 0, 0};
    CHECK_EQ(can_get(d, &(can_signal_t){8, 8, false, true}), -2);
    CHECK_EQ(can_get(d, &(can_signal_t){8, 8, false, false}), 254);
    CHECK_EQ(can_get(kFrame, &(can_signal_t){60, 4, false, true}), -2);
    CHECK_EQ(can_get(kFrame, &(can_signal_t){39, 12, true, true}), -1894);
    CHECK_EQ(can_get(kFrame, &(can_signal_t){0, 1, false, true}), -1); /* 1-bit signed */
}

TEST(set_writes_only_its_bits) {
    uint8_t d[8];
    memcpy(d, kFrame, 8);
    const can_signal_t moto = {13, 10, true, false};
    can_set(d, &moto, 0x15A);
    CHECK_EQ(can_get(d, &moto), 0x15A);
    CHECK_EQ(d[0], 0x01);
    CHECK_EQ(d[1] & 0xC0, 0x23 & 0xC0); /* bits 7..6 of byte 1 untouched */
    CHECK_EQ(d[2] & 0x0F, 0x45 & 0x0F); /* bits 3..0 of byte 2 untouched */
    CHECK_MEM(d + 3, kFrame + 3, 5);

    const can_signal_t intel = {4, 12, false, true};
    memcpy(d, kFrame, 8);
    can_set(d, &intel, -100);
    CHECK_EQ(can_get(d, &intel), -100);
    CHECK_EQ(d[0] & 0x0F, 0x01);
    CHECK_MEM(d + 2, kFrame + 2, 6);
}

TEST(round_trips) {
    uint8_t d[8] = {0};
    const can_signal_t sigs[] = {
        {0, 64, false, false}, {7, 64, true, false}, {33, 7, false, true}, {38, 19, true, true},
    };
    const int64_t vals[] = {(int64_t)0x8000000000000001ull, 0x7EDCBA9876543210, -64, -200000};
    for (unsigned i = 0; i < 4; i++) {
        memset(d, 0xA5, sizeof d);
        can_set(d, &sigs[i], vals[i]);
        CHECK_EQ(can_get(d, &sigs[i]), vals[i]);
    }
}
