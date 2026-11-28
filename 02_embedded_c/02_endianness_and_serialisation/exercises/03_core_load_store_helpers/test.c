#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(loads_at_every_offset) {
    uint8_t *buf = malloc(12);
    REQUIRE(buf != NULL);
    const uint8_t pattern[12] = {0x80, 0x01, 0xF2, 0x03, 0x84, 0x05, 0xF6, 0x07,
                                 0x88, 0x09, 0xFA, 0x0B};
    memcpy(buf, pattern, 12);
    for (unsigned off = 0; off <= 8; off++) {
        const uint8_t *p = buf + off;
        CHECK_EQ(load_le16(p), (uint16_t)(p[0] | p[1] << 8));
        CHECK_EQ(load_be16(p), (uint16_t)(p[0] << 8 | p[1]));
        CHECK_EQ(load_le32(p), (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
                                   (uint32_t)p[3] << 24);
        CHECK_EQ(load_be32(p), (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 |
                                   (uint32_t)p[2] << 8 | (uint32_t)p[3]);
    }
    free(buf);
}

TEST(stores_exact_bytes_and_nothing_else) {
    uint8_t b[8];
    memset(b, 0xEE, sizeof b);
    store_be32(b + 1, 0x11223344u);
    const uint8_t be[8] = {0xEE, 0x11, 0x22, 0x33, 0x44, 0xEE, 0xEE, 0xEE};
    CHECK_MEM(b, be, 8);
    memset(b, 0xEE, sizeof b);
    store_le32(b + 3, 0x11223344u);
    const uint8_t le[8] = {0xEE, 0xEE, 0xEE, 0x44, 0x33, 0x22, 0x11, 0xEE};
    CHECK_MEM(b, le, 8);
    memset(b, 0xEE, sizeof b);
    store_be16(b, 0xABCDu);
    store_le16(b + 5, 0xABCDu);
    const uint8_t h[8] = {0xAB, 0xCD, 0xEE, 0xEE, 0xEE, 0xCD, 0xAB, 0xEE};
    CHECK_MEM(b, h, 8);
}

TEST(round_trips) {
    uint8_t b[4];
    store_le32(b, 0xFEDCBA98u);
    CHECK_EQ(load_le32(b), 0xFEDCBA98u);
    CHECK_EQ(load_be32(b), 0x98BADCFEu);
    store_be16(b, 0x8001u);
    CHECK_EQ(load_be16(b), 0x8001u);
}
