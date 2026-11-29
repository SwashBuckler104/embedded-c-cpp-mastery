#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static const uint8_t kCheck[] = "123456789";

TEST(bitwise_check_value) {
    CHECK_EQ(crc16_bitwise(kCheck, 9), 0x29B1u);
    CHECK_EQ(crc16_bitwise(kCheck, 0), 0xFFFFu);
}

TEST(table_entries) {
    uint16_t t[256];
    crc16_table_build(t);
    CHECK_EQ(t[0], 0x0000u);
    CHECK_EQ(t[1], 0x1021u); /* one bit at the bottom of the byte: the polynomial itself */
    CHECK_EQ(t[0x80], 0x9188u);
    CHECK_EQ(t[0xFF], 0x1EF0u);
}

TEST(table_matches_bitwise) {
    uint16_t t[256];
    crc16_table_build(t);
    CHECK_EQ(crc16_update(t, CRC16_INIT, kCheck, 9), 0x29B1u);
    uint8_t buf[300];
    uint32_t x = 12345u;
    for (unsigned i = 0; i < sizeof buf; i++) {
        x = x * 1103515245u + 12345u;
        buf[i] = (uint8_t)(x >> 16);
    }
    for (size_t n = 0; n <= sizeof buf; n += 37) {
        CHECK_EQ(crc16_update(t, CRC16_INIT, buf, n), crc16_bitwise(buf, n));
    }
}

TEST(streaming_in_pieces) {
    uint16_t t[256];
    crc16_table_build(t);
    for (size_t split = 0; split <= 9; split++) {
        uint16_t crc = crc16_update(t, CRC16_INIT, kCheck, split);
        crc = crc16_update(t, crc, kCheck + split, 9 - split);
        CHECK_EQ(crc, 0x29B1u);
    }
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0; i < 9; i++) {
        crc = crc16_update(t, crc, &kCheck[i], 1);
    }
    CHECK_EQ(crc, 0x29B1u);
}
