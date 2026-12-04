/*
 * Exercise 06 - interview (25-30 min) - `aligned_malloc` and `aligned_free` on top of `malloc`
 *
 * A classic: "malloc only guarantees alignment suitable for any basic type. Write
 * aligned_malloc(size, align) for DMA buffers that need 64-byte alignment, and the matching
 * aligned_free." The trick is to over-allocate, round up, and remember the original pointer
 * just before the block you return.
 *
 *      malloc() returns raw:
 *      raw                                          aligned (multiple of align)
 *      |<-- slack -->|<- void* raw stored here ->|<--------- size bytes ---------->|
 *                    ^ aligned - sizeof(void *)  ^ returned to the caller
 *
 *     // align: power of two (any, including 1). Returns NULL for align 0 or not a power
 *     // of two, size 0, or allocation failure / size overflow.
 *     void *aligned_malloc(size_t size, size_t align);
 *     void  aligned_free(void *p);          // NULL is a no-op
 *
 * RULES
 *   - Use malloc/free only (no aligned_alloc, posix_memalign, memalign).
 *   - The stored pointer must itself be correctly aligned for a void * store, or written with
 *     memcpy.
 *   - No leaks: the checks run under ASan with leak detection.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

void *aligned_malloc(size_t size, size_t align) {
    /* TODO: allocate extra, align the pointer, remember the original */
    (void)size;
    (void)align;
    return NULL;
}

void aligned_free(void *p) {
    /* TODO: free the pointer malloc returned, not p */
    (void)p;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_alignment_and_full_usability(void) {
    for (size_t align = 1; align <= 4096; align <<= 1) {
        for (size_t size = 1; size <= 300; size += 37) {
            uint8_t *p = aligned_malloc(size, align);
            if (!check(p != NULL, __LINE__)) return;
            check_eq((uintmax_t)((uintptr_t)p % align), 0u, __LINE__);
            memset(p, 0xAB, size); /* ASan: every byte must be inside the allocation */
            check_eq((uintmax_t)p[size - 1], 0xAB, __LINE__);
            aligned_free(p);
        }
    }
}

static void test_many_live_blocks(void) {
    void *blocks[64];
    for (size_t i = 0; i < 64; i++) {
        blocks[i] = aligned_malloc(i + 1, (size_t)64);
        if (!check(blocks[i] != NULL, __LINE__)) return;
        check_eq((uintmax_t)((uintptr_t)blocks[i] % 64u), 0u, __LINE__);
    }
    for (size_t i = 0; i < 64; i++) {
        aligned_free(blocks[i]); /* ASan's leak check verifies the raw pointers were freed */
    }
}

static void test_invalid_requests(void) {
    check(aligned_malloc(16, 0) == NULL, __LINE__);
    check(aligned_malloc(16, 24) == NULL, __LINE__); /* not a power of two */
    check(aligned_malloc(0, 16) == NULL, __LINE__);
    check(aligned_malloc(SIZE_MAX - 4u, 64) == NULL, __LINE__);
    aligned_free(NULL);
}

int main(void) {
    run("alignment and full usability", test_alignment_and_full_usability);
    run("many live blocks", test_many_live_blocks);
    run("invalid requests", test_invalid_requests);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Allocate size + align - 1 + sizeof(void *) bytes. Check that sum for overflow.
 *
 * 2. aligned = (raw + sizeof(void *) + align - 1) & ~(align - 1), computed on uintptr_t. There are
 *    always at least sizeof(void *) bytes before aligned.
 *
 * 3. Store with memcpy((char *)aligned - sizeof(void *), &raw, sizeof raw), so the store works
 *    even when align < alignof(void *). Read it back the same way in aligned_free.
 *
 * FOLLOW-UP QUESTIONS
 *   - What is the worst-case memory overhead? How would you reduce it for small alignments?
 *   - How do aligned_alloc (C11) and posix_memalign differ in their requirements?
 *   - Why must the caller never pass an aligned_malloc pointer to plain free?
 */
