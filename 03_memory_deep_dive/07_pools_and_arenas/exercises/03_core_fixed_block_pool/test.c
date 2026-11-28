#include <stdalign.h>
#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(16) uint8_t s_mem[1000];

TEST(init_rounds_block_size) {
    pool_t p;
    CHECK(pool_init(&p, s_mem, sizeof s_mem, 20)); /* rounds to 24 on 64-bit */
    CHECK_EQ(p.block_size % alignof(void *), 0u);
    CHECK(p.block_size >= 20u);
    CHECK_EQ(pool_free_count(&p), sizeof s_mem / p.block_size);
    CHECK(pool_init(&p, s_mem, sizeof s_mem, 1)); /* must still hold a pointer */
    CHECK(p.block_size >= sizeof(void *));
    CHECK(!pool_init(&p, s_mem, 4, 64));
}

TEST(alloc_all_distinct_then_exhausted) {
    pool_t p;
    REQUIRE(pool_init(&p, s_mem, sizeof s_mem, 32));
    void *blocks[64];
    size_t n = 0;
    while ((blocks[n] = pool_alloc(&p)) != NULL) {
        CHECK_EQ((uintptr_t)blocks[n] % alignof(void *), 0u);
        CHECK((uint8_t *)blocks[n] >= s_mem && (uint8_t *)blocks[n] + 32 <= s_mem + sizeof s_mem);
        memset(blocks[n], (int)n, 32); /* overwrite the whole block: allowed once allocated */
        n++;
    }
    CHECK_EQ(n, sizeof s_mem / 32);
    CHECK_EQ(pool_free_count(&p), 0);
    for (size_t i = 0; i < n; i++) {
        const uint8_t *b = blocks[i];
        if (b[0] != (uint8_t)i || b[31] != (uint8_t)i) {
            CHECK(0 && "two allocations share memory");
            return;
        }
    }
}

TEST(lifo_reuse_and_counts) {
    pool_t p;
    REQUIRE(pool_init(&p, s_mem, 160, 32)); /* 5 blocks */
    void *a = pool_alloc(&p);
    void *b = pool_alloc(&p);
    REQUIRE(a && b);
    pool_free(&p, a);
    CHECK_EQ_PTR(pool_alloc(&p), a);
    pool_free(&p, b);
    pool_free(&p, a);
    pool_free(&p, NULL);
    CHECK_EQ(pool_free_count(&p), 5);
}
