#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(8) uint8_t s_mem[64 * 16 + 40];
static uint8_t s_other[16];

TEST(alloc_lowest_first_and_exhaust) {
    hpool_t p;
    REQUIRE(hpool_init(&p, s_mem, 5 * 16, 16));
    for (size_t i = 0; i < 5; i++) {
        CHECK_EQ_PTR(hpool_alloc(&p), s_mem + i * 16);
    }
    CHECK(hpool_alloc(&p) == NULL);
    CHECK_EQ(hpool_in_use(&p), 5);
    CHECK_EQ(hpool_free(&p, s_mem + 32), POOL_OK);
    CHECK_EQ_PTR(hpool_alloc(&p), s_mem + 32); /* lowest free again */
}

TEST(sixty_four_block_limit) {
    hpool_t p;
    REQUIRE(hpool_init(&p, s_mem, sizeof s_mem, 16));
    CHECK_EQ(p.count, 64);
    size_t n = 0;
    while (hpool_alloc(&p) != NULL) {
        n++;
    }
    CHECK_EQ(n, 64);
}

TEST(misuse_is_reported_and_harmless) {
    hpool_t p;
    REQUIRE(hpool_init(&p, s_mem, 4 * 16, 16));
    uint8_t *a = hpool_alloc(&p);
    REQUIRE(a != NULL);
    CHECK_EQ(hpool_free(&p, NULL), POOL_ERR_NULL);
    CHECK_EQ(hpool_free(&p, s_other), POOL_ERR_FOREIGN);
    CHECK_EQ(hpool_free(&p, s_mem + 4 * 16), POOL_ERR_FOREIGN); /* one past the end */
    CHECK_EQ(hpool_free(&p, a + 3), POOL_ERR_MISALIGNED);
    CHECK_EQ(hpool_free(&p, s_mem + 16), POOL_ERR_DOUBLE_FREE); /* never allocated */
    CHECK_EQ(hpool_in_use(&p), 1);
    CHECK_EQ(hpool_free(&p, a), POOL_OK);
    CHECK_EQ(hpool_free(&p, a), POOL_ERR_DOUBLE_FREE);
    CHECK_EQ(hpool_in_use(&p), 0);
}

TEST(freed_block_is_poisoned) {
    hpool_t p;
    REQUIRE(hpool_init(&p, s_mem, 4 * 16, 16));
    uint8_t *a = hpool_alloc(&p);
    REQUIRE(a != NULL);
    memset(a, 0x11, 16);
    CHECK_EQ(hpool_free(&p, a), POOL_OK);
    for (int i = 0; i < 16; i++) {
        CHECK_EQ(a[i], HPOOL_POISON);
    }
}
