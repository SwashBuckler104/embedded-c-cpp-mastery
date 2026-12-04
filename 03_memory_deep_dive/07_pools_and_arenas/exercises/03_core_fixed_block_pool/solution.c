/*
 * Solution 03 - A fixed-block pool with an in-place free list
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    void *free_head;
    size_t block_size;
    size_t count;
    size_t free_count;
    uint8_t *start;
    uint8_t *end;
} pool_t;

/* ===================== SOLUTION ===================== */

bool pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size) {
    size_t bs = block_size < sizeof(void *) ? sizeof(void *) : block_size;
    bs = (bs + alignof(void *) - 1u) & ~(alignof(void *) - 1u);
    const size_t count = mem_size / bs;
    if (mem == NULL || count == 0u) {
        return false;
    }
    uint8_t *base = mem;
    for (size_t i = 0; i < count; i++) {
        void *next = (i + 1u < count) ? (void *)(base + (i + 1u) * bs) : NULL;
        memcpy(base + i * bs, &next, sizeof next); /* link block i -> i+1 */
    }
    p->free_head = base;
    p->block_size = bs;
    p->count = count;
    p->free_count = count;
    p->start = base;
    p->end = base + count * bs;
    return true;
}

void *pool_alloc(pool_t *p) {
    void *blk = p->free_head;
    if (blk == NULL) {
        return NULL;
    }
    memcpy(&p->free_head, blk, sizeof p->free_head); /* head = blk->next */
    p->free_count--;
    return blk;
}

void pool_free(pool_t *p, void *blk) {
    if (blk == NULL) {
        return;
    }
    memcpy(blk, &p->free_head, sizeof p->free_head); /* blk->next = head */
    p->free_head = blk;
    p->free_count++;
}

size_t pool_free_count(const pool_t *p) { return p->free_count; }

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

static _Alignas(16) uint8_t s_mem[1000];

static void test_init_rounds_block_size(void) {
    pool_t p;
    check(pool_init(&p, s_mem, sizeof s_mem, 20), __LINE__); /* rounds to 24 on 64-bit */
    check_eq((uintmax_t)(p.block_size % alignof(void *)), 0u, __LINE__);
    check(p.block_size >= 20u, __LINE__);
    check_eq((uintmax_t)pool_free_count(&p), (uintmax_t)(sizeof s_mem / p.block_size), __LINE__);
    check(pool_init(&p, s_mem, sizeof s_mem, 1), __LINE__); /* must still hold a pointer */
    check(p.block_size >= sizeof(void *), __LINE__);
    check(!pool_init(&p, s_mem, 4, 64), __LINE__);
}

static void test_alloc_all_distinct_then_exhausted(void) {
    pool_t p;
    if (!check(pool_init(&p, s_mem, sizeof s_mem, 32), __LINE__)) return;
    void *blocks[64];
    size_t n = 0;
    while ((blocks[n] = pool_alloc(&p)) != NULL) {
        check_eq((uintmax_t)((uintptr_t)blocks[n] % alignof(void *)), 0u, __LINE__);
        check((uint8_t *)blocks[n] >= s_mem && (uint8_t *)blocks[n] + 32 <= s_mem + sizeof s_mem,
              __LINE__);
        memset(blocks[n], (int)n, 32); /* overwrite the whole block: allowed once allocated */
        n++;
    }
    check_eq((uintmax_t)n, (uintmax_t)(sizeof s_mem / 32), __LINE__);
    check_eq((uintmax_t)pool_free_count(&p), 0, __LINE__);
    for (size_t i = 0; i < n; i++) {
        const uint8_t *b = blocks[i];
        if (b[0] != (uint8_t)i || b[31] != (uint8_t)i) {
            check(0 && "two allocations share memory", __LINE__);
            return;
        }
    }
}

static void test_lifo_reuse_and_counts(void) {
    pool_t p;
    if (!check(pool_init(&p, s_mem, 160, 32), __LINE__)) return; /* 5 blocks */
    void *a = pool_alloc(&p);
    void *b = pool_alloc(&p);
    if (!check(a && b, __LINE__)) return;
    pool_free(&p, a);
    check_ptr(pool_alloc(&p), a, __LINE__);
    pool_free(&p, b);
    pool_free(&p, a);
    pool_free(&p, NULL);
    check_eq((uintmax_t)pool_free_count(&p), 5, __LINE__);
}

int main(void) {
    run("init rounds block size", test_init_rounds_block_size);
    run("alloc all distinct then exhausted", test_alloc_all_distinct_then_exhausted);
    run("lifo reuse and counts", test_lifo_reuse_and_counts);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
