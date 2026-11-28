#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(64) uint8_t s_mem[256];

TEST(alignment_from_unaligned_base) {
    arena_t a;
    arena_init(&a, s_mem + 1, 200); /* deliberately unaligned base */
    uint8_t *c = arena_alloc(&a, 1, 1);
    uint32_t *w = arena_alloc(&a, sizeof(uint32_t), 4);
    double *d = arena_alloc(&a, sizeof(double), 8);
    uint8_t *line = arena_alloc(&a, 32, 32);
    REQUIRE(c && w && d && line);
    CHECK_EQ_PTR(c, s_mem + 1);
    CHECK_EQ((uintptr_t)w % 4u, 0u);
    CHECK_EQ((uintptr_t)d % 8u, 0u);
    CHECK_EQ((uintptr_t)line % 32u, 0u);
    CHECK((uint8_t *)w >= c + 1 && (uint8_t *)d >= (uint8_t *)(w + 1));
}

TEST(exhaustion_and_reset) {
    arena_t a;
    arena_init(&a, s_mem, 64);
    CHECK(arena_alloc(&a, 60, 1) != NULL);
    CHECK_EQ(arena_remaining(&a), 4);
    CHECK(arena_alloc(&a, 5, 1) == NULL);
    CHECK_EQ(arena_remaining(&a), 4);     /* failure changes nothing */
    CHECK(arena_alloc(&a, 4, 1) != NULL); /* exact fit */
    CHECK(arena_alloc(&a, SIZE_MAX, 1) == NULL);
    arena_reset(&a);
    CHECK_EQ(arena_remaining(&a), 64);
    CHECK_EQ_PTR(arena_alloc(&a, 8, 8), s_mem);
}

TEST(padding_counts_toward_capacity) {
    arena_t a;
    arena_init(&a, s_mem + 1, 16);
    CHECK(arena_alloc(&a, 8, 16) == NULL); /* needs 15 pad + 8 > 16 */
    CHECK(arena_alloc(&a, 0, 8) != NULL);  /* consumes 7 pad bytes */
    CHECK_EQ(arena_remaining(&a), 9);
}
