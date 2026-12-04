/*
 * Exercise 04 - core (25-35 min) - A pool that catches double frees and foreign pointers
 *
 * The in-place free list from exercise 03 is fast but trusting: freeing a block twice links it
 * into the list twice, and freeing a pointer from elsewhere corrupts the list. Safety-oriented
 * firmware wants a pool that detects and reports misuse. Track ownership in a bitmap, and
 * poison freed blocks to make use-after-free visible.
 *
 *     typedef enum {
 *         POOL_OK, POOL_ERR_NULL, POOL_ERR_FOREIGN, POOL_ERR_MISALIGNED, POOL_ERR_DOUBLE_FREE
 *     } pool_status_t;
 *     #define HPOOL_MAX_BLOCKS 64u
 *     #define HPOOL_POISON 0xDDu
 *     typedef struct { uint8_t *start; size_t block_size; size_t count; uint64_t used; } hpool_t;
 *
 *     // count = min(mem/bs, 64)
 *     bool          hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size);
 *     // lowest free block, O(1) with a bit scan
 *     void         *hpool_alloc(hpool_t *p);
 *     pool_status_t hpool_free(hpool_t *p, void *blk);       // validates, then poisons the block
 *     size_t        hpool_in_use(const hpool_t *p);
 *
 * RULES
 *   - hpool_free checks, in order: NULL, outside [start, start + count * bs) (foreign), not on a
 *     block boundary (misaligned), and not currently allocated (double free). On any error,
 *     change nothing.
 *   - On success, fill the block with HPOOL_POISON and clear its bit.
 *   - hpool_alloc returns the lowest-index free block. __builtin_ctzll(~used) finds it in O(1)
 *     (check for the all-used case first: ctz(0) is undefined).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    POOL_OK,
    POOL_ERR_NULL,
    POOL_ERR_FOREIGN,
    POOL_ERR_MISALIGNED,
    POOL_ERR_DOUBLE_FREE
} pool_status_t;
#define HPOOL_MAX_BLOCKS 64u
#define HPOOL_POISON 0xDDu
typedef struct {
    uint8_t *start;
    size_t block_size;
    size_t count;
    uint64_t used;
} hpool_t;

/* ===================== YOUR CODE ===================== */

bool hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size) {
    (void)p;
    (void)mem;
    (void)mem_size;
    (void)block_size;
    return false; /* TODO */
}

void *hpool_alloc(hpool_t *p) {
    (void)p;
    return NULL; /* TODO */
}

pool_status_t hpool_free(hpool_t *p, void *blk) {
    (void)p;
    (void)blk;
    return POOL_OK; /* TODO: validate! */
}

size_t hpool_in_use(const hpool_t *p) {
    (void)p;
    return 0; /* TODO */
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

static _Alignas(8) uint8_t s_mem[64 * 16 + 40];
static uint8_t s_other[16];

static void test_alloc_lowest_first_and_exhaust(void) {
    hpool_t p;
    if (!check(hpool_init(&p, s_mem, 5 * 16, 16), __LINE__)) return;
    for (size_t i = 0; i < 5; i++) {
        check_ptr(hpool_alloc(&p), s_mem + i * 16, __LINE__);
    }
    check(hpool_alloc(&p) == NULL, __LINE__);
    check_eq((uintmax_t)hpool_in_use(&p), 5, __LINE__);
    check_eq((uintmax_t)hpool_free(&p, s_mem + 32), (uintmax_t)POOL_OK, __LINE__);
    check_ptr(hpool_alloc(&p), s_mem + 32, __LINE__); /* lowest free again */
}

static void test_sixty_four_block_limit(void) {
    hpool_t p;
    if (!check(hpool_init(&p, s_mem, sizeof s_mem, 16), __LINE__)) return;
    check_eq((uintmax_t)p.count, 64, __LINE__);
    size_t n = 0;
    while (hpool_alloc(&p) != NULL) {
        n++;
    }
    check_eq((uintmax_t)n, 64, __LINE__);
}

static void test_misuse_is_reported_and_harmless(void) {
    hpool_t p;
    if (!check(hpool_init(&p, s_mem, 4 * 16, 16), __LINE__)) return;
    uint8_t *a = hpool_alloc(&p);
    if (!check(a != NULL, __LINE__)) return;
    check_eq((uintmax_t)hpool_free(&p, NULL), (uintmax_t)POOL_ERR_NULL, __LINE__);
    check_eq((uintmax_t)hpool_free(&p, s_other), (uintmax_t)POOL_ERR_FOREIGN, __LINE__);
    /* one past the end */
    check_eq((uintmax_t)hpool_free(&p, s_mem + 4 * 16), (uintmax_t)POOL_ERR_FOREIGN, __LINE__);
    check_eq((uintmax_t)hpool_free(&p, a + 3), (uintmax_t)POOL_ERR_MISALIGNED, __LINE__);
    /* never allocated */
    check_eq((uintmax_t)hpool_free(&p, s_mem + 16), (uintmax_t)POOL_ERR_DOUBLE_FREE, __LINE__);
    check_eq((uintmax_t)hpool_in_use(&p), 1, __LINE__);
    check_eq((uintmax_t)hpool_free(&p, a), (uintmax_t)POOL_OK, __LINE__);
    check_eq((uintmax_t)hpool_free(&p, a), (uintmax_t)POOL_ERR_DOUBLE_FREE, __LINE__);
    check_eq((uintmax_t)hpool_in_use(&p), 0, __LINE__);
}

static void test_freed_block_is_poisoned(void) {
    hpool_t p;
    if (!check(hpool_init(&p, s_mem, 4 * 16, 16), __LINE__)) return;
    uint8_t *a = hpool_alloc(&p);
    if (!check(a != NULL, __LINE__)) return;
    memset(a, 0x11, 16);
    check_eq((uintmax_t)hpool_free(&p, a), (uintmax_t)POOL_OK, __LINE__);
    for (int i = 0; i < 16; i++) {
        check_eq((uintmax_t)a[i], (uintmax_t)HPOOL_POISON, __LINE__);
    }
}

int main(void) {
    run("alloc lowest first and exhaust", test_alloc_lowest_first_and_exhaust);
    run("sixty four block limit", test_sixty_four_block_limit);
    run("misuse is reported and harmless", test_misuse_is_reported_and_harmless);
    run("freed block is poisoned", test_freed_block_is_poisoned);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Index = (blk - start) / block_size. Misaligned when (blk - start) % block_size != 0. Compare
 *    addresses as uintptr_t, because blk may point outside the pool.
 *
 * 2. Mask off bits at or above count when looking for a free block: build valid = (count == 64) ?
 *    ~0ull : ((1ull << count) - 1).
 *
 * 3. Report errors through the return value and let the caller decide. On a device: count them,
 *    log once, and possibly fault into a safe state.
 *
 * FOLLOW-UP QUESTIONS
 *   - What's the cost versus exercise 03? (8 bytes of bitmap, a bit scan, and a memset per free.)
 *   - How do you detect writes after free? (Check the poison pattern when re-allocating, as debug
 *     heaps do.)
 */
