/*
 * asan_aware_pool.c - ASan only knows about malloc'd, stack and global
 * memory. A fixed-block pool carved out of one static array (the usual
 * embedded allocator) is a single "valid" object to ASan, so a use after
 * pool_free or an overflow into the next block goes unnoticed.
 *
 * The fix is ASan's manual poisoning interface: poison a block when it is
 * freed and unpoison it when it is handed out. Under a non-ASan build the
 * macros compile to nothing, and debug fill patterns (0xDD for freed memory)
 * make stale reads visible instead.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb/compiler.h"
#include "emb_test.h"

#ifdef EMB_HAVE_ASAN
#include <sanitizer/asan_interface.h>
#define POOL_POISON(p, n) ASAN_POISON_MEMORY_REGION((p), (n))
#define POOL_UNPOISON(p, n) ASAN_UNPOISON_MEMORY_REGION((p), (n))
#else
#define POOL_POISON(p, n) ((void)(p), (void)(n))
#define POOL_UNPOISON(p, n) ((void)(p), (void)(n))
#endif

#define BLOCK_SIZE 32u
#define BLOCKS 4u

static _Alignas(16) uint8_t g_arena[BLOCKS * BLOCK_SIZE];
static void *g_free_list;

static void pool_init(void) {
    g_free_list = NULL;
    for (size_t i = BLOCKS; i-- > 0;) {
        void *b = &g_arena[i * BLOCK_SIZE];
        memcpy(b, &g_free_list, sizeof g_free_list); /* next pointer stored in the block */
        g_free_list = b;
    }
    POOL_POISON(g_arena, sizeof g_arena); /* nothing handed out yet */
}

static void *pool_alloc(void) {
    void *b = g_free_list;
    if (b == NULL) {
        return NULL;
    }
    POOL_UNPOISON(b, BLOCK_SIZE);
    memcpy(&g_free_list, b, sizeof g_free_list);
    return b;
}

static void pool_free(void *b) {
    memset(b, 0xDD, BLOCK_SIZE); /* debug pattern: stale reads see 0xDDDDDDDD */
    memcpy(b, &g_free_list, sizeof g_free_list);
    g_free_list = b;
    POOL_POISON(b, BLOCK_SIZE); /* any access now is reported by ASan */
}

TEST(pool_blocks_are_poisoned_when_free) {
    pool_init();
    uint8_t *a = pool_alloc();
    uint8_t *b = pool_alloc();
    REQUIRE(a != NULL && b != NULL);
    memset(a, 1, BLOCK_SIZE);
    memset(b, 2, BLOCK_SIZE);
#ifdef EMB_HAVE_ASAN
    CHECK(!__asan_address_is_poisoned(a));
    CHECK(__asan_address_is_poisoned(g_arena + 3 * BLOCK_SIZE)); /* never allocated */
#endif
    pool_free(a);
#ifdef EMB_HAVE_ASAN
    CHECK(__asan_address_is_poisoned(a)); /* a stale a->x would now be reported */
    CHECK(__asan_address_is_poisoned(a + BLOCK_SIZE - 1));
    CHECK(!__asan_address_is_poisoned(b));
#endif
    uint8_t *c = pool_alloc(); /* LIFO: gets a's block back */
    CHECK_EQ_PTR(c, a);
    CHECK_EQ(c[BLOCK_SIZE - 1], 0xDD); /* the debug fill, visible in every build */
}
