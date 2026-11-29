#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static const uint8_t *bytes(const char *s) { return (const uint8_t *)s; }

TEST(sum8_makes_the_total_zero) {
    /* Intel HEX record :0300300002337A1E -> data bytes 03 00 30 00 02 33 7A, checksum 1E */
    const uint8_t rec[] = {0x03, 0x00, 0x30, 0x00, 0x02, 0x33, 0x7A};
    CHECK_EQ(checksum_sum8(rec, sizeof rec), 0x1Eu);
    CHECK_EQ(checksum_sum8(rec, 0), 0u);
    const uint8_t one[] = {0x01};
    CHECK_EQ(checksum_sum8(one, 1), 0xFFu);
}

TEST(xor8) {
    const uint8_t d[] = {0x0F, 0xF0, 0x55};
    CHECK_EQ(checksum_xor8(d, sizeof d), 0xAAu);
    CHECK_EQ(checksum_xor8(d, 0), 0u);
}

TEST(fletcher16_reference_values) {
    CHECK_EQ(fletcher16(bytes("abcde"), 5), 0xC8F0u);
    CHECK_EQ(fletcher16(bytes("abcdef"), 6), 0x2057u);
    CHECK_EQ(fletcher16(bytes("abcdefgh"), 8), 0x0627u);
    CHECK_EQ(fletcher16(bytes(""), 0), 0u);
}

TEST(fletcher_sees_order_sum_does_not) {
    const uint8_t a[] = {1, 2, 3};
    const uint8_t b[] = {3, 2, 1};
    CHECK_EQ(checksum_sum8(a, 3), checksum_sum8(b, 3));
    CHECK_EQ(checksum_xor8(a, 3), checksum_xor8(b, 3));
    CHECK_NE(fletcher16(a, 3), fletcher16(b, 3));
}

TEST(nmea_sentences) {
    CHECK(nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47"));
    CHECK(nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47\r\n"));
    CHECK(nmea_valid("$A*41"));
    CHECK(nmea_valid("$GPGLL,,,,,,V,N*64"));
    CHECK(!nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*48"));
    CHECK(!nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,"));
    CHECK(!nmea_valid("GPGLL,,,,,,V,N*64"));
    CHECK(!nmea_valid("$A*4"));
    CHECK(!nmea_valid("$A*G1"));
}
