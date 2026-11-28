#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(16) uint8_t s_mem[4096];
static const size_t kCounts[SLAB_CLASSES] = {8, 8, 4, 2};

TEST(init_checks_capacity) {
    slab_t s;
    CHECK(slab_init(&s, s_mem, sizeof s_mem, kCounts));
    const size_t too_many[SLAB_CLASSES] = {0, 0, 0, 100};
    CHECK(!slab_init(&s, s_mem, sizeof s_mem, too_many));
    CHECK(!slab_init(&s, s_mem + 8, 1000, kCounts)); /* not 16-aligned */
}

TEST(smallest_fitting_class) {
    slab_t s;
    REQUIRE(slab_init(&s, s_mem, sizeof s_mem, kCounts));
    uint8_t *a = slab_alloc(&s, 20);
    REQUIRE(a != NULL);
    CHECK_EQ(slab_free_count(&s, 1), 7); /* came from the 32-byte class */
    memset(a, 0x5A, 32);
    CHECK(slab_alloc(&s, 0) == NULL);
    CHECK(slab_alloc(&s, 129) == NULL);
    CHECK_EQ((uintptr_t)slab_alloc(&s, 128) % 16u, 0u);
}

TEST(fallback_to_larger_class) {
    slab_t s;
    REQUIRE(slab_init(&s, s_mem, sizeof s_mem, kCounts));
    for (int i = 0; i < 8; i++) {
        REQUIRE(slab_alloc(&s, 10) != NULL); /* drain the 16-byte class */
    }
    CHECK_EQ(slab_free_count(&s, 0), 0);
    CHECK(slab_alloc(&s, 10) != NULL);
    CHECK_EQ(slab_free_count(&s, 1), 7); /* served by the 32-byte class */
}

TEST(free_routes_to_owning_class) {
    slab_t s;
    REQUIRE(slab_init(&s, s_mem, sizeof s_mem, kCounts));
    void *small = slab_alloc(&s, 16);
    void *big = slab_alloc(&s, 100);
    REQUIRE(small && big);
    CHECK(slab_free(&s, big));
    CHECK_EQ(slab_free_count(&s, 3), 2);
    CHECK(slab_free(&s, small));
    CHECK_EQ(slab_free_count(&s, 0), 8);
    CHECK(!slab_free(&s, (uint8_t *)big + 4)); /* inside a block, not its start */
    CHECK(!slab_free(&s, s_mem + 4000));       /* beyond all classes */
}
