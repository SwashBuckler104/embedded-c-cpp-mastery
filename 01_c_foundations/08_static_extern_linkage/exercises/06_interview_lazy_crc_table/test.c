#include "api.h"
#include "emb_test.h"

/* Bitwise reference implementation. */
static uint8_t crc8_bitwise(const uint8_t *d, size_t n) {
    uint8_t crc = 0;
    for (size_t i = 0; i < n; i++) {
        crc ^= d[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x80u) {
                crc = (uint8_t)((unsigned)(crc << 1) ^ 0x07u);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

TEST(check_value) {
    const uint8_t msg[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CHECK_EQ(crc8(msg, sizeof msg), 0xF4);
    CHECK_EQ(crc8(msg, 0), 0x00);
}

TEST(table_built_once_same_pointer) {
    const uint8_t *a = crc8_table();
    const uint8_t *b = crc8_table();
    REQUIRE(a != NULL);
    CHECK_EQ_PTR(a, b);
    CHECK_EQ(a[1], 0x07);
    CHECK_EQ(a[0x80], 0x89);
    const uint8_t x[3] = {1, 2, 3};
    (void)crc8(x, 3);
    CHECK_EQ(crc8_table_builds(), 1);
}

TEST(matches_bitwise_reference) {
    uint8_t buf[64];
    for (size_t i = 0; i < sizeof buf; i++) {
        buf[i] = (uint8_t)(i * 37u + 11u);
    }
    for (size_t n = 0; n <= sizeof buf; n++) {
        CHECK_EQ(crc8(buf, n), crc8_bitwise(buf, n));
    }
}

TEST(appending_crc_gives_zero) {
    uint8_t frame[4] = {0x01, 0x23, 0x45, 0};
    frame[3] = crc8(frame, 3);
    CHECK_EQ(crc8(frame, 4), 0); /* how a receiver validates a frame */
}
