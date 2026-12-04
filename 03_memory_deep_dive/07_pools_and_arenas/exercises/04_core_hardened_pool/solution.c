/*
 * Solution 04 - A pool that catches double frees and foreign pointers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

static uint64_t valid_mask(size_t count) {
    return (count >= 64u) ? ~0ull : ((1ull << count) - 1ull);
}

bool hpool_init(hpool_t *p, void *mem, size_t mem_size, size_t block_size) {
    if (mem == NULL || block_size == 0u) {
        return false;
    }
    size_t count = mem_size / block_size;
    if (count > HPOOL_MAX_BLOCKS) {
        count = HPOOL_MAX_BLOCKS;
    }
    if (count == 0u) {
        return false;
    }
    p->start = mem;
    p->block_size = block_size;
    p->count = count;
    p->used = 0;
    return true;
}

void *hpool_alloc(hpool_t *p) {
    const uint64_t free_bits = ~p->used & valid_mask(p->count);
    if (free_bits == 0u) {
        return NULL; /* ctz(0) would be undefined */
    }
    const unsigned idx = (unsigned)__builtin_ctzll(free_bits);
    p->used |= 1ull << idx;
    return p->start + (size_t)idx * p->block_size;
}

pool_status_t hpool_free(hpool_t *p, void *blk) {
    if (blk == NULL) {
        return POOL_ERR_NULL;
    }
    const uintptr_t lo = (uintptr_t)p->start;
    const uintptr_t hi = lo + p->count * p->block_size;
    const uintptr_t a = (uintptr_t)blk;
    if (a < lo || a >= hi) {
        return POOL_ERR_FOREIGN;
    }
    if ((a - lo) % p->block_size != 0u) {
        return POOL_ERR_MISALIGNED;
    }
    const size_t idx = (a - lo) / p->block_size;
    const uint64_t bit = 1ull << idx;
    if ((p->used & bit) == 0u) {
        return POOL_ERR_DOUBLE_FREE;
    }
    memset(blk, HPOOL_POISON, p->block_size); /* stale readers now see 0xDD */
    p->used &= ~bit;
    return POOL_OK;
}

size_t hpool_in_use(const hpool_t *p) { return (size_t)__builtin_popcountll(p->used); }

/* ============ CHECKS (same as exercise.c) ============ */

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
