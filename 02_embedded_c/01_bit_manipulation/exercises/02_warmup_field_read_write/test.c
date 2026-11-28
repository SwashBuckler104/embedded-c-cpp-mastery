#include "api.h"
#include "emb_test.h"

TEST(read_fields) {
    const uint32_t reg = 0xDEADBEEFu;
    CHECK_EQ(field_read(reg, 0, 4), 0xFu);
    CHECK_EQ(field_read(reg, 4, 8), 0xEEu);
    CHECK_EQ(field_read(reg, 28, 4), 0xDu);
    CHECK_EQ(field_read(reg, 31, 1), 1u);
    CHECK_EQ(field_read(reg, 0, 32), 0xDEADBEEFu);
}

TEST(write_keeps_neighbours) {
    CHECK_EQ(field_write(0xFFFFFFFFu, 8, 4, 0x0u), 0xFFFFF0FFu);
    CHECK_EQ(field_write(0x00000000u, 8, 4, 0xAu), 0x00000A00u);
    CHECK_EQ(field_write(0x12345678u, 0, 32, 0xCAFEF00Du), 0xCAFEF00Du);
    CHECK_EQ(field_write(0x00000000u, 31, 1, 1u), 0x80000000u);
}

TEST(write_ignores_oversized_value) {
    /* 0x1F does not fit a 4-bit field: only 0xF may land, bit 4 must not spill. */
    CHECK_EQ(field_write(0x00000000u, 4, 4, 0x1Fu), 0x000000F0u);
}

TEST(round_trip_all_positions) {
    for (unsigned w = 1; w <= 32; w++) {
        for (unsigned off = 0; off + w <= 32; off++) {
            const uint32_t v = 0x5A5A5A5Au & (0xFFFFFFFFu >> (32u - w));
            const uint32_t r = field_write(0xC3C3C3C3u, off, w, v);
            if (field_read(r, off, w) != v) {
                CHECK_EQ(field_read(r, off, w), v);
                return;
            }
        }
    }
}
