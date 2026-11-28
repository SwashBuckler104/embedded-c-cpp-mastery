#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Reference: one bit at a time. */
static uint32_t ref_get(const uint8_t *buf, size_t off, unsigned n) {
    uint32_t r = 0;
    for (unsigned i = 0; i < n; i++) {
        const size_t p = off + i;
        r = (r << 1) | ((buf[p / 8] >> (7u - p % 8u)) & 1u);
    }
    return r;
}

TEST(example_from_readme) {
    const uint8_t buf[2] = {0xB6, 0x5C};
    CHECK_EQ(get_bits(buf, 3, 7), 0x59);
    CHECK_EQ(get_bits(buf, 0, 16), 0xB65C);
    CHECK_EQ(get_bits(buf, 5, 0), 0);
}

TEST(get_matches_reference_everywhere) {
    /* Exact-size heap buffer: ASan catches any read past the last byte. */
    enum { N = 9 };
    uint8_t *buf = malloc(N);
    REQUIRE(buf != NULL);
    const uint8_t init[N] = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x23, 0x45, 0x67, 0x89};
    memcpy(buf, init, N);
    for (unsigned n = 0; n <= 32; n++) {
        for (size_t off = 0; off + n <= N * 8; off++) {
            if (get_bits(buf, off, n) != ref_get(buf, off, n)) {
                CHECK_EQ(get_bits(buf, off, n), ref_get(buf, off, n));
                free(buf);
                return;
            }
        }
    }
    free(buf);
}

TEST(put_then_get_and_neighbours_untouched) {
    enum { N = 8 };
    for (unsigned n = 1; n <= 32; n++) {
        for (size_t off = 0; off + n <= N * 8; off += 3) {
            uint8_t buf[N];
            uint8_t before[N];
            memset(buf, 0xA5, N);
            memcpy(before, buf, N);
            const uint32_t v = 0x6B3D91F7u & (0xFFFFFFFFu >> (32u - n));
            put_bits(buf, off, n, v);
            if (get_bits(buf, off, n) != v) {
                CHECK_EQ(get_bits(buf, off, n), v);
                return;
            }
            /* every bit outside [off, off+n) is unchanged */
            for (size_t p = 0; p < N * 8; p++) {
                if (p >= off && p < off + n) {
                    continue;
                }
                if (ref_get(buf, p, 1) != ref_get(before, p, 1)) {
                    CHECK(0 && "put_bits changed a bit outside the field");
                    return;
                }
            }
        }
    }
}
