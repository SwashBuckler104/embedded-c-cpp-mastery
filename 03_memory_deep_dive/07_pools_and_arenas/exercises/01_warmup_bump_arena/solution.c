/*
 * Solution 01 - A bump arena
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t *base;
    size_t cap;
    size_t used;
} arena_t;

/* ===================== SOLUTION ===================== */

void arena_init(arena_t *a, void *mem, size_t cap) {
    a->base = mem;
    a->cap = cap;
    a->used = 0;
}

void *arena_alloc(arena_t *a, size_t size, size_t align) {
    const uintptr_t next = (uintptr_t)(a->base + a->used);
    const size_t pad = (size_t)((0u - next) & (align - 1u));
    const size_t left = a->cap - a->used;
    if (pad > left || size > left - pad) {
        return NULL;
    }
    void *p = a->base + a->used + pad;
    a->used += pad + size;
    return p;
}

void arena_reset(arena_t *a) { a->used = 0; }

size_t arena_remaining(const arena_t *a) { return a->cap - a->used; }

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
