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
 *
 * Build and run it twice, with and without ASan, and compare:
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address asan_aware_pool.c -o asan_aware_pool && ./asan_aware_pool
 *   gcc -std=c17 -Wall -Wextra -g asan_aware_pool.c -o asan_aware_pool && ./asan_aware_pool
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in (-fsanitize=address). */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

#ifdef HAVE_ASAN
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

#ifdef HAVE_ASAN
static const char *poisoned(const void *p) {
    return __asan_address_is_poisoned(p) ? "poisoned" : "usable";
}
#endif

int main(void) {
    pool_init();
    uint8_t *a = pool_alloc();
    uint8_t *b = pool_alloc();
    if (a == NULL || b == NULL) {
        return 1;
    }
    memset(a, 1, BLOCK_SIZE);
    memset(b, 2, BLOCK_SIZE);

#ifdef HAVE_ASAN
    printf("--- Built with ASan: blocks are poisoned while free ---\n");
    printf("block a (allocated)        : %s\n", poisoned(a));
    printf("block 3 (never handed out) : %s\n", poisoned(g_arena + 3 * BLOCK_SIZE));
    pool_free(a);
    printf("block a after pool_free    : %s   (a stale read of a[0] would now be reported)\n",
           poisoned(a));
    printf("block b (still allocated)  : %s\n", poisoned(b));
#else
    printf("--- Built without ASan: no poisoning, only the debug fill pattern ---\n");
    pool_free(a);
#endif

    uint8_t *c = pool_alloc(); /* the free list is LIFO: c gets a's block back */
    printf("c got a's old block back   : %s\n", c == a ? "yes" : "no");
    printf("last byte of c             : 0x%02X  (the 0xDD fill from pool_free)\n",
           (unsigned)c[BLOCK_SIZE - 1]);
    return 0;
}
