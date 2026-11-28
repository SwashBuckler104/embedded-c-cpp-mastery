#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(decodes_big_endian_at_any_offset) {
    static const uint8_t frame[8] = {0x00, 0x07, 0x01, 0x00, 0x00, 0x00, 0x30, 0x39};
    _Alignas(8) uint8_t ring[32];
    for (size_t off = 0; off < 8; off++) {
        memset(ring, 0, sizeof ring);
        memcpy(ring + off, frame, 8);
        frame_hdr_t h;
        CHECK(parse_header(ring + off, 8, &h));
        CHECK_EQ(h.type, 7);
        CHECK_EQ(h.length, 256);
        CHECK_EQ(h.seq, 12345);
    }
}

TEST(short_input_rejected) {
    const uint8_t b[7] = {0};
    frame_hdr_t h;
    CHECK(!parse_header(b, 7, &h));
}
