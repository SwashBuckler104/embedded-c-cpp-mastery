#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(rfc1071_example) {
    const uint8_t d[8] = {0x00, 0x01, 0xF2, 0x03, 0xF4, 0xF5, 0xF6, 0xF7};
    CHECK_EQ(inet_checksum(d, 8), 0x220D);
}

TEST(ipv4_header_at_odd_offset) {
    /* A real IPv4 header (checksum field zeroed): 45 00 00 73 00 00 40 00 40 11 00 00 c0 a8 00 01 c0 a8 00 c7 */
    const uint8_t hdr[20] = {0x45, 0x00, 0x00, 0x73, 0x00, 0x00, 0x40, 0x00, 0x40, 0x11,
                             0x00, 0x00, 0xC0, 0xA8, 0x00, 0x01, 0xC0, 0xA8, 0x00, 0xC7};
    _Alignas(4) uint8_t rx[32];
    memcpy(rx + 1, hdr, sizeof hdr); /* odd offset, as in a receive ring buffer */
    const uint16_t c = inet_checksum(rx + 1, sizeof hdr);
    CHECK_EQ(c, 0xB861);
    rx[1 + 10] = (uint8_t)(c >> 8); /* store the field big-endian */
    rx[1 + 11] = (uint8_t)(c & 0xFFu);
    CHECK_EQ(inet_checksum(rx + 1, sizeof hdr), 0); /* receiver verification */
}

TEST(odd_length) {
    const uint8_t d[3] = {0x12, 0x34, 0x56};
    /* 0x1234 + 0x5600 = 0x6834 -> ~ = 0x97CB */
    CHECK_EQ(inet_checksum(d, 3), 0x97CB);
    CHECK_EQ(inet_checksum(d, 0), 0xFFFF);
}
