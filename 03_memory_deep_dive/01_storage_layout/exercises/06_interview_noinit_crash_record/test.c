#include <string.h>

#include "api.h"
#include "emb_test.h"

static void fill(crash_record_t *r, uint32_t word) {
    uint32_t *w = (uint32_t *)r; /* the struct is six uint32_t members */
    for (size_t i = 0; i < sizeof *r / 4u; i++) {
        w[i] = word;
    }
}

TEST(power_on_garbage_is_invalid) {
    crash_record_t r;
    fill(&r, 0x00000000u);
    CHECK(!crash_record_valid(&r));
    fill(&r, 0xFFFFFFFFu);
    CHECK(!crash_record_valid(&r));
    uint32_t seed = 1u;
    for (int i = 0; i < 1000; i++) {
        uint32_t *w = (uint32_t *)&r;
        for (size_t k = 0; k < 6; k++) {
            seed = seed * 1103515245u + 12345u;
            w[k] = seed;
        }
        CHECK(!crash_record_valid(&r));
    }
    fill(&r, 0x12345678u);
    r.magic = CRASH_MAGIC; /* magic alone must not be enough */
    CHECK(!crash_record_valid(&r));
}

TEST(save_then_valid_and_counting) {
    crash_record_t r;
    fill(&r, 0xA5A5A5A5u); /* garbage from power-on */
    crash_record_save(&r, 0x08001234u, 0x08000F01u, 0x00000400u);
    CHECK(crash_record_valid(&r));
    CHECK_EQ(r.reset_count, 1);
    CHECK_EQ(r.pc, 0x08001234u);
    crash_record_save(&r, 0x08005678u, 0x0u, 0x0u);
    CHECK_EQ(r.reset_count, 2);
    CHECK(crash_record_valid(&r));
    crash_record_clear(&r);
    CHECK(!crash_record_valid(&r));
    crash_record_save(&r, 1u, 2u, 3u);
    CHECK_EQ(r.reset_count, 1);
}

TEST(every_single_bit_flip_detected) {
    crash_record_t r;
    memset(&r, 0, sizeof r);
    crash_record_save(&r, 0x08001234u, 0x08000F01u, 0x00008200u);
    uint8_t *bytes = (uint8_t *)&r;
    for (size_t i = 0; i < sizeof r; i++) {
        for (unsigned b = 0; b < 8; b++) {
            bytes[i] ^= (uint8_t)(1u << b);
            if (crash_record_valid(&r)) {
                CHECK(0 && "a single-bit flip was not detected");
                return;
            }
            bytes[i] ^= (uint8_t)(1u << b);
        }
    }
    CHECK(crash_record_valid(&r));
}
