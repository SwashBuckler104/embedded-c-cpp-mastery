/*
 * Exercise 05 - core (30-40 min) - Make a fixed-block pool visible to the sanitizers
 *
 * Embedded code allocates from static pools, not malloc, and that blinds ASan: the whole pool
 * is one valid global array, so a use after pool_free, an overflow into the neighbouring block,
 * or a double free all go unreported. Build a pool that cooperates with the tools, with three
 * layers of defence that work together:
 *
 * 1. ASan poisoning (under ASan builds): free blocks and the redzones between blocks are
 *    poisoned. POOL_POISON/POOL_UNPOISON above do nothing in other builds.
 * 2. Fill patterns (every build): newly allocated blocks are filled with 0xCD, and freed blocks
 *    with 0xDD, so stale reads and uninitialised use show up as recognisable garbage.
 * 3. Checks: freeing a pointer that isn't the start of a block from this pool, or a block that
 *    isn't allocated (a double free), is refused and counted, and never corrupts the pool.
 *
 *     #define POOL_BLOCK_SIZE 24      // usable bytes per block
 *     #define POOL_REDZONE    8       // poisoned gap after each block
 *     #define POOL_BLOCKS     6
 *
 *     void   pool_init(pool_t *p);
 *     void  *pool_alloc(pool_t *p);            // NULL when empty; fills with 0xCD
 *     bool   pool_free(pool_t *p, void *blk);  // false (bad_frees++) for invalid/double frees
 *     size_t pool_available(const pool_t *p);
 *
 * The pool_t layout is above: a _Alignas(8) byte arena of POOL_BLOCKS * (POOL_BLOCK_SIZE +
 * POOL_REDZONE) bytes, an allocated flag per block, and the bad_frees counter. Block i starts
 * at arena + i * (POOL_BLOCK_SIZE + POOL_REDZONE).
 *
 * RULES
 *   - No heap. O(POOL_BLOCKS) per call is fine.
 *   - Never touch user bytes of a block after poisoning it (ASan would rightly report the pool
 *     itself). Fill first, then poison.
 *   - Under ASan, the checks test __asan_address_is_poisoned on free blocks, redzones and live
 *     blocks.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <sanitizer/asan_interface.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

#ifdef HAVE_ASAN
#define POOL_POISON(p, n) ASAN_POISON_MEMORY_REGION((p), (n))
#define POOL_UNPOISON(p, n) ASAN_UNPOISON_MEMORY_REGION((p), (n))
#else
#define POOL_POISON(p, n) ((void)(p), (void)(n))
#define POOL_UNPOISON(p, n) ((void)(p), (void)(n))
#endif

#define POOL_BLOCK_SIZE 24u
#define POOL_REDZONE 8u
#define POOL_STRIDE (POOL_BLOCK_SIZE + POOL_REDZONE)
#define POOL_BLOCKS 6u

typedef struct {
    _Alignas(8) uint8_t arena[POOL_BLOCKS * POOL_STRIDE];
    bool allocated[POOL_BLOCKS];
    uint32_t bad_frees;
} pool_t;

/* ===================== YOUR CODE ===================== */

void pool_init(pool_t *p) {
    /* TODO: flags, fill pattern, poisoning */
    memset(p->allocated, 0, sizeof p->allocated);
    p->bad_frees = 0;
}

void *pool_alloc(pool_t *p) {
    /* TODO */
    (void)p;
    return NULL;
}

bool pool_free(pool_t *p, void *blk) {
    /* TODO */
    (void)p;
    (void)blk;
    return false;
}

size_t pool_available(const pool_t *p) {
    /* TODO */
    (void)p;
    return 0;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static pool_t g_pool;

#ifdef HAVE_ASAN
#define POISONED(addr) __asan_address_is_poisoned(addr)
#endif

static void test_alloc_fills_and_exhausts(void) {
    pool_init(&g_pool);
    check_eq((uintmax_t)pool_available(&g_pool), (uintmax_t)POOL_BLOCKS, __LINE__);
    uint8_t *blocks[POOL_BLOCKS];
    for (size_t i = 0; i < POOL_BLOCKS; i++) {
        blocks[i] = pool_alloc(&g_pool);
        if (!check(blocks[i] != NULL, __LINE__)) return;
        check_eq((uintmax_t)blocks[i][0], 0xCD, __LINE__);
        check_eq((uintmax_t)blocks[i][POOL_BLOCK_SIZE - 1], 0xCD, __LINE__);
    }
    check(pool_alloc(&g_pool) == NULL, __LINE__);
    check_eq((uintmax_t)pool_available(&g_pool), 0, __LINE__);
    check_eq((uintmax_t)((uintptr_t)(blocks[1] - blocks[0])), (uintmax_t)POOL_STRIDE, __LINE__);
}

static void test_free_fills_with_dead_pattern(void) {
    pool_init(&g_pool);
    uint8_t *a = pool_alloc(&g_pool);
    if (!check(a != NULL, __LINE__)) return;
    memset(a, 0x42, POOL_BLOCK_SIZE);
    check(pool_free(&g_pool, a), __LINE__);
    check_eq((uintmax_t)pool_available(&g_pool), (uintmax_t)POOL_BLOCKS, __LINE__);
#ifndef HAVE_ASAN
    check_eq((uintmax_t)a[5], 0xDD, __LINE__); /* without ASan, a stale read sees the pattern */
#endif
    uint8_t *b = pool_alloc(&g_pool);
    check_ptr(b, a, __LINE__);
    check_eq((uintmax_t)b[5], 0xCD, __LINE__);
}

static void test_bad_and_double_frees_are_refused(void) {
    pool_init(&g_pool);
    uint8_t *a = pool_alloc(&g_pool);
    uint8_t *b = pool_alloc(&g_pool);
    if (!check(a != NULL && b != NULL, __LINE__)) return;
    int on_stack = 0;
    check(!pool_free(&g_pool, &on_stack), __LINE__);
    check(!pool_free(&g_pool, a + 1), __LINE__);
    check(!pool_free(&g_pool, NULL), __LINE__);
    check(pool_free(&g_pool, a), __LINE__);
    check(!pool_free(&g_pool, a), __LINE__); /* double free */
    check_eq((uintmax_t)g_pool.bad_frees, 4, __LINE__);
    check_eq((uintmax_t)pool_available(&g_pool), (uintmax_t)(POOL_BLOCKS - 1), __LINE__);
    check(pool_free(&g_pool, b), __LINE__);
}

#ifdef HAVE_ASAN
static void test_asan_sees_free_blocks_and_redzones(void) {
    pool_init(&g_pool);
    check(POISONED(g_pool.arena), __LINE__);
    uint8_t *a = pool_alloc(&g_pool);
    if (!check(a != NULL, __LINE__)) return;
    check(!POISONED(a), __LINE__);
    check(!POISONED(a + POOL_BLOCK_SIZE - 1), __LINE__);
    check(POISONED(a + POOL_BLOCK_SIZE), __LINE__); /* redzone: catches a one-past-the-end write */
    check(POISONED(a + POOL_STRIDE), __LINE__);     /* the next, still free, block */
    check(pool_free(&g_pool, a), __LINE__);
    check(POISONED(a), __LINE__);                   /* use after free is now reported */
}
#endif

int main(void) {
    run("alloc fills and exhausts", test_alloc_fills_and_exhausts);
    run("free fills with dead pattern", test_free_fills_with_dead_pattern);
    run("bad and double frees are refused", test_bad_and_double_frees_are_refused);
#ifdef HAVE_ASAN
    run("asan sees free blocks and redzones", test_asan_sees_free_blocks_and_redzones);
#endif

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. pool_init: clear the flags, then unpoison the whole arena (it may be a re-initialisation, and
 *    writing into poisoned memory is exactly what ASan reports), fill it with 0xDD, and poison it.
 *
 * 2. To validate a pointer in pool_free: compute off = (uint8_t *)blk - p->arena only after
 *    checking that blk lies inside the arena (compare as uintptr_t), then require off % stride ==
 *    0.
 *
 * 3. pool_alloc: find a free block, mark it, POOL_UNPOISON(block, POOL_BLOCK_SIZE) (only the
 *    usable part, so the redzone stays poisoned), then memset(block, 0xCD, POOL_BLOCK_SIZE).
 */
