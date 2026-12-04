/*
 * Exercise 01 - warm-up (10-15 min) - A bump arena
 *
 * The simplest deterministic allocator: a region, an offset, and "align the offset, then add
 * the size". There's no individual free, only a reset.
 *
 *     typedef struct { uint8_t *base; size_t cap; size_t used; } arena_t;
 *     void  arena_init(arena_t *a, void *mem, size_t cap);
 *     // align: power of two. NULL (and no change) if it doesn't fit. size 0 returns a valid
 *     // aligned pointer and consumes only the padding.
 *     void *arena_alloc(arena_t *a, size_t size, size_t align);
 *     void  arena_reset(arena_t *a);
 *     size_t arena_remaining(const arena_t *a);
 *
 * RULES
 *   - Align the address, not just the offset, because base may itself be unaligned.
 *   - No overflow when size is huge: check against the remaining space, never compute used + size
 *     first.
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

typedef struct {
    uint8_t *base;
    size_t cap;
    size_t used;
} arena_t;

/* ===================== YOUR CODE ===================== */

void arena_init(arena_t *a, void *mem, size_t cap) {
    a->base = mem;
    a->cap = cap;
    a->used = 0;
}

void *arena_alloc(arena_t *a, size_t size, size_t align) {
    (void)a;
    (void)size;
    (void)align;
    return NULL; /* TODO */
}

void arena_reset(arena_t *a) { (void)a; /* TODO */ }

size_t arena_remaining(const arena_t *a) {
    (void)a;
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

static _Alignas(64) uint8_t s_mem[256];

static void test_alignment_from_unaligned_base(void) {
    arena_t a;
    arena_init(&a, s_mem + 1, 200); /* deliberately unaligned base */
    uint8_t *c = arena_alloc(&a, 1, 1);
    uint32_t *w = arena_alloc(&a, sizeof(uint32_t), 4);
    double *d = arena_alloc(&a, sizeof(double), 8);
    uint8_t *line = arena_alloc(&a, 32, 32);
    if (!check(c && w && d && line, __LINE__)) return;
    check_ptr(c, s_mem + 1, __LINE__);
    check_eq((uintmax_t)((uintptr_t)w % 4u), 0u, __LINE__);
    check_eq((uintmax_t)((uintptr_t)d % 8u), 0u, __LINE__);
    check_eq((uintmax_t)((uintptr_t)line % 32u), 0u, __LINE__);
    check((uint8_t *)w >= c + 1 && (uint8_t *)d >= (uint8_t *)(w + 1), __LINE__);
}

static void test_exhaustion_and_reset(void) {
    arena_t a;
    arena_init(&a, s_mem, 64);
    check(arena_alloc(&a, 60, 1) != NULL, __LINE__);
    check_eq((uintmax_t)arena_remaining(&a), 4, __LINE__);
    check(arena_alloc(&a, 5, 1) == NULL, __LINE__);
    check_eq((uintmax_t)arena_remaining(&a), 4, __LINE__);     /* failure changes nothing */
    check(arena_alloc(&a, 4, 1) != NULL, __LINE__); /* exact fit */
    check(arena_alloc(&a, SIZE_MAX, 1) == NULL, __LINE__);
    arena_reset(&a);
    check_eq((uintmax_t)arena_remaining(&a), 64, __LINE__);
    check_ptr(arena_alloc(&a, 8, 8), s_mem, __LINE__);
}

static void test_padding_counts_toward_capacity(void) {
    arena_t a;
    arena_init(&a, s_mem + 1, 16);
    check(arena_alloc(&a, 8, 16) == NULL, __LINE__); /* needs 15 pad + 8 > 16 */
    check(arena_alloc(&a, 0, 8) != NULL, __LINE__);  /* consumes 7 pad bytes */
    check_eq((uintmax_t)arena_remaining(&a), 9, __LINE__);
}

int main(void) {
    run("alignment from unaligned base", test_alignment_from_unaligned_base);
    run("exhaustion and reset", test_exhaustion_and_reset);
    run("padding counts toward capacity", test_padding_counts_toward_capacity);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. pad = (0 - (uintptr_t)(base + used)) & (align - 1) bytes bring the next address to alignment.
 *
 * 2. It fits iff pad <= cap - used and size <= cap - used - pad.
 *
 * 3. On failure leave used unchanged, so a later, smaller request can still succeed.
 */
