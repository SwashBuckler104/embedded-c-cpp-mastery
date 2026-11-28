#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(8) uint8_t s_heap[2048];

static uint32_t rd(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}
static void wr(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

static uint8_t *a, *b, *c;

static void setup(void) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    a = mm_malloc(40);   /* 48-byte block */
    b = mm_malloc(40);
    c = mm_malloc(40);
    REQUIRE(a && b && c);
}

TEST(healthy_heaps_pass) {
    setup();
    CHECK(mm_check());
    mm_free(b);
    CHECK(mm_check());
    mm_free(a);
    mm_free(c);
    CHECK(mm_check());
}

TEST(footer_mismatch_detected) {
    setup();
    wr(b + 48 - 8, rd(b - 4) ^ 0x10u); /* corrupt b's footer */
    CHECK(!mm_check());
}

TEST(stray_flag_bits_detected) {
    setup();
    wr(b - 4, rd(b - 4) | 0x2u);
    wr(b + 48 - 8, rd(b + 48 - 8) | 0x2u); /* consistent, but bit 1 must be 0 */
    CHECK(!mm_check());
}

TEST(adjacent_free_blocks_detected) {
    setup();
    mm_free(a);                                 /* a is free (b allocated next to it) */
    wr(b - 4, rd(b - 4) & ~1u);                 /* mark b free without coalescing */
    wr(b + 48 - 8, rd(b + 48 - 8) & ~1u);
    CHECK(!mm_check());
}

TEST(block_running_off_the_heap_detected) {
    setup();
    const uint32_t huge = (uint32_t)(sizeof s_heap) | 1u;
    wr(c - 4, huge); /* c claims to extend past the end */
    CHECK(!mm_check());
}

TEST(clobbered_prologue_detected) {
    setup();
    wr(s_heap + 4, 0u);
    CHECK(!mm_check());
}
