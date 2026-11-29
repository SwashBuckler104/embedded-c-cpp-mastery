#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb/compiler.h"
#include "emb_test.h"

/* Under ASan: exact-size malloc, so any overrun is reported. Otherwise: a big arena where every
 * byte after the block is a guard pattern, so even a large overrun is caught without corrupting
 * anything. One allocation at a time. */
#define ARENA_SIZE (128u * 1024u)
#ifndef EMB_HAVE_ASAN
static uint8_t g_arena[ARENA_SIZE];
static size_t g_used;
#endif

void *log_alloc(size_t n) {
#ifdef EMB_HAVE_ASAN
    return malloc(n == 0u ? 1u : n);
#else
    if (n > ARENA_SIZE) {
        return NULL;
    }
    g_used = n;
    memset(g_arena, 0xCD, n);
    memset(g_arena + n, 0xA5, ARENA_SIZE - n);
    return g_arena;
#endif
}

void log_free(void *p) {
#ifdef EMB_HAVE_ASAN
    free(p);
#else
    (void)p;
#endif
}

static int arena_guard_intact(void) {
#ifdef EMB_HAVE_ASAN
    return 1;
#else
    for (size_t i = g_used; i < ARENA_SIZE; i++) {
        if (g_arena[i] != 0xA5u) {
            return 0;
        }
    }
    return 1;
#endif
}

TEST(sample_layout) { CHECK_EQ(sizeof(imu_sample_t), 20u); }

TEST(small_and_large_logs_within_the_limit) {
    const uint16_t counts[] = {1, 100, 3276}; /* 3276 * 20 = 65520 bytes: the largest that fits */
    for (unsigned i = 0; i < 3; i++) {
        imu_sample_t *log = imu_log_alloc(counts[i]);
        REQUIRE(log != NULL);
        CHECK_EQ(log[counts[i] - 1u].flags, 0u);
        CHECK_EQ(log[0].t_us, 0u);
        CHECK(arena_guard_intact());
        log_free(log);
    }
}

TEST(too_large_or_empty_is_refused) {
    CHECK(imu_log_alloc(0) == NULL);
    CHECK(imu_log_alloc(3277) == NULL); /* 65540 bytes */
    CHECK(arena_guard_intact());
    CHECK(imu_log_alloc(3300) == NULL); /* 66000 bytes: truncated to 464 by a 16-bit cast */
    CHECK(arena_guard_intact());
    CHECK(imu_log_alloc(6553) == NULL); /* 131060 bytes: truncated to 65524, just under the limit */
    CHECK(arena_guard_intact());
}
