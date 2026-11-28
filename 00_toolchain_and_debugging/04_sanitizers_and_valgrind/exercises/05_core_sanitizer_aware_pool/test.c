#include <string.h>

#include "api.h"
#include "emb_test.h"

static pool_t g_pool;

#ifdef EMB_HAVE_ASAN
#define POISONED(addr) __asan_address_is_poisoned(addr)
#endif

TEST(alloc_fills_and_exhausts) {
    pool_init(&g_pool);
    CHECK_EQ(pool_available(&g_pool), POOL_BLOCKS);
    uint8_t *blocks[POOL_BLOCKS];
    for (size_t i = 0; i < POOL_BLOCKS; i++) {
        blocks[i] = pool_alloc(&g_pool);
        REQUIRE(blocks[i] != NULL);
        CHECK_EQ(blocks[i][0], 0xCD);
        CHECK_EQ(blocks[i][POOL_BLOCK_SIZE - 1], 0xCD);
    }
    CHECK(pool_alloc(&g_pool) == NULL);
    CHECK_EQ(pool_available(&g_pool), 0);
    CHECK_EQ((uintptr_t)(blocks[1] - blocks[0]), POOL_STRIDE);
}

TEST(free_fills_with_dead_pattern) {
    pool_init(&g_pool);
    uint8_t *a = pool_alloc(&g_pool);
    REQUIRE(a != NULL);
    memset(a, 0x42, POOL_BLOCK_SIZE);
    CHECK(pool_free(&g_pool, a));
    CHECK_EQ(pool_available(&g_pool), POOL_BLOCKS);
#ifndef EMB_HAVE_ASAN
    CHECK_EQ(a[5], 0xDD); /* without ASan, a stale read sees the pattern */
#endif
    uint8_t *b = pool_alloc(&g_pool);
    CHECK_EQ_PTR(b, a);
    CHECK_EQ(b[5], 0xCD);
}

TEST(bad_and_double_frees_are_refused) {
    pool_init(&g_pool);
    uint8_t *a = pool_alloc(&g_pool);
    uint8_t *b = pool_alloc(&g_pool);
    REQUIRE(a != NULL && b != NULL);
    int on_stack = 0;
    CHECK(!pool_free(&g_pool, &on_stack));
    CHECK(!pool_free(&g_pool, a + 1));
    CHECK(!pool_free(&g_pool, NULL));
    CHECK(pool_free(&g_pool, a));
    CHECK(!pool_free(&g_pool, a)); /* double free */
    CHECK_EQ(g_pool.bad_frees, 4);
    CHECK_EQ(pool_available(&g_pool), POOL_BLOCKS - 1);
    CHECK(pool_free(&g_pool, b));
}

#ifdef EMB_HAVE_ASAN
TEST(asan_sees_free_blocks_and_redzones) {
    pool_init(&g_pool);
    CHECK(POISONED(g_pool.arena));
    uint8_t *a = pool_alloc(&g_pool);
    REQUIRE(a != NULL);
    CHECK(!POISONED(a));
    CHECK(!POISONED(a + POOL_BLOCK_SIZE - 1));
    CHECK(POISONED(a + POOL_BLOCK_SIZE)); /* redzone: catches a one-past-the-end write */
    CHECK(POISONED(a + POOL_STRIDE));     /* the next, still free, block */
    CHECK(pool_free(&g_pool, a));
    CHECK(POISONED(a));                   /* use after free is now reported */
}
#endif
