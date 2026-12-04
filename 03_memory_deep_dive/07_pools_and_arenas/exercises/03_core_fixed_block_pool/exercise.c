/*
 * Exercise 03 - core (20-30 min) - A fixed-block pool with an in-place free list
 *
 * The workhorse of embedded memory management: N blocks of the same size, carved from a static
 * array at init. The free list is threaded through the free blocks themselves: each free
 * block's first bytes hold a pointer to the next free block. So there's no metadata array, O(1)
 * alloc and free, and zero external fragmentation.
 *
 *      init:        head -> [B0|next]-> [B1|next]-> [B2|next]-> NULL
 *      alloc():     returns B0; head -> B1
 *      free(B0):    B0.next = head; head = B0          (LIFO: cache-warm reuse)
 *
 *     typedef struct { void *free_head; size_t block_size; size_t count; size_t free_count;
 *                      uint8_t *start; uint8_t *end; } pool_t;
 *     // block_size is rounded up to a multiple of alignof(void *) and to at least
 *     // sizeof(void *). mem must be aligned to alignof(void *). Returns false if not even one
 *     // block fits.
 *     bool   pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size);
 *     void  *pool_alloc(pool_t *p);            // NULL when exhausted
 *     void   pool_free(pool_t *p, void *blk);  // NULL is a no-op
 *     size_t pool_free_count(const pool_t *p);
 *
 * RULES
 *   - No heap, no per-block header, O(1) alloc and free.
 *   - Read and write the in-block next pointer with memcpy: the block is just bytes.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

bool pool_init(pool_t *p, void *mem, size_t mem_size, size_t block_size) {
    (void)p;
    (void)mem;
    (void)mem_size;
    (void)block_size;
    return false; /* TODO */
}

void *pool_alloc(pool_t *p) {
    (void)p;
    return NULL; /* TODO */
}

void pool_free(pool_t *p, void *blk) {
    (void)p;
    (void)blk; /* TODO */
}

size_t pool_free_count(const pool_t *p) {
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

/*
 * HINTS (read one at a time)
 *
 * 1. Round the block size: bs = max(block_size, sizeof(void *)), then up to a multiple of
 *    alignof(void *). The block count is mem_size / bs.
 *
 * 2. Init: link block i to block i + 1 and the last one to NULL.
 *
 * 3. Alloc: blk = head; memcpy(&head, blk, sizeof head);. Free: memcpy(blk, &head, sizeof head);
 *    head = blk;.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is a pool deterministic while a heap isn't? What's the cost? (Internal fragmentation,
 *     since every allocation takes a full block.)
 *   - How do you choose the block count? (The worst-case number of objects alive at once: from a
 *     queue depth, the number of sockets, and so on. Add a high-water counter and log it.)
 *   - FreeRTOS has no generic pool. How would you give each message queue its own pool?
 */
