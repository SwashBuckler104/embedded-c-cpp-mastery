/*
 * Solution 05 - A slab allocator with size classes
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SLAB_CLASSES 4
typedef struct {
    void *head;
    uint8_t *start;
    uint8_t *end;
    size_t block_size;
    size_t free_count;
} slab_class_t;
typedef struct {
    slab_class_t cls[SLAB_CLASSES];
} slab_t;

/* ===================== SOLUTION ===================== */

static const size_t kClassSize[SLAB_CLASSES] = {16u, 32u, 64u, 128u};

static void init_class(slab_class_t *c, uint8_t *start, size_t bs, size_t count) {
    c->start = start;
    c->end = start + bs * count;
    c->block_size = bs;
    c->free_count = count;
    c->head = (count > 0u) ? start : NULL;
    for (size_t i = 0; i < count; i++) {
        void *next = (i + 1u < count) ? (void *)(start + (i + 1u) * bs) : NULL;
        memcpy(start + i * bs, &next, sizeof next);
    }
}

static void *class_alloc(slab_class_t *c) {
    void *blk = c->head;
    if (blk != NULL) {
        memcpy(&c->head, blk, sizeof c->head);
        c->free_count--;
    }
    return blk;
}

bool slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]) {
    if (mem == NULL || ((uintptr_t)mem & 15u) != 0u) {
        return false;
    }
    size_t need = 0;
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        if (counts[i] > (SIZE_MAX - need) / kClassSize[i]) {
            return false;
        }
        need += counts[i] * kClassSize[i];
    }
    if (need > mem_size) {
        return false;
    }
    uint8_t *cur = mem;
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        init_class(&s->cls[i], cur, kClassSize[i], counts[i]);
        cur += counts[i] * kClassSize[i];
    }
    return true;
}

void *slab_alloc(slab_t *s, size_t size) {
    if (size == 0u) {
        return NULL;
    }
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        if (size <= kClassSize[i]) {
            void *p = class_alloc(&s->cls[i]); /* smallest fitting class, then larger ones */
            if (p != NULL) {
                return p;
            }
        }
    }
    return NULL;
}

bool slab_free(slab_t *s, void *p) {
    const uintptr_t a = (uintptr_t)p;
    for (unsigned i = 0; i < SLAB_CLASSES; i++) {
        slab_class_t *c = &s->cls[i];
        if (a >= (uintptr_t)c->start && a < (uintptr_t)c->end) {
            if ((a - (uintptr_t)c->start) % c->block_size != 0u) {
                return false;
            }
            memcpy(p, &c->head, sizeof c->head);
            c->head = p;
            c->free_count++;
            return true;
        }
    }
    return false;
}

size_t slab_free_count(const slab_t *s, unsigned cls) {
    return (cls < SLAB_CLASSES) ? s->cls[cls].free_count : 0u;
}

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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static _Alignas(16) uint8_t s_mem[4096];
static const size_t kCounts[SLAB_CLASSES] = {8, 8, 4, 2};

static void test_init_checks_capacity(void) {
    slab_t s;
    check(slab_init(&s, s_mem, sizeof s_mem, kCounts), __LINE__);
    const size_t too_many[SLAB_CLASSES] = {0, 0, 0, 100};
    check(!slab_init(&s, s_mem, sizeof s_mem, too_many), __LINE__);
    check(!slab_init(&s, s_mem + 8, 1000, kCounts), __LINE__); /* not 16-aligned */
}

static void test_smallest_fitting_class(void) {
    slab_t s;
    if (!check(slab_init(&s, s_mem, sizeof s_mem, kCounts), __LINE__)) return;
    uint8_t *a = slab_alloc(&s, 20);
    if (!check(a != NULL, __LINE__)) return;
    check_eq((uintmax_t)slab_free_count(&s, 1), 7, __LINE__); /* came from the 32-byte class */
    memset(a, 0x5A, 32);
    check(slab_alloc(&s, 0) == NULL, __LINE__);
    check(slab_alloc(&s, 129) == NULL, __LINE__);
    check_eq((uintmax_t)((uintptr_t)slab_alloc(&s, 128) % 16u), 0u, __LINE__);
}

static void test_fallback_to_larger_class(void) {
    slab_t s;
    if (!check(slab_init(&s, s_mem, sizeof s_mem, kCounts), __LINE__)) return;
    for (int i = 0; i < 8; i++) {
        if (!check(slab_alloc(&s, 10) != NULL, __LINE__)) return; /* drain the 16-byte class */
    }
    check_eq((uintmax_t)slab_free_count(&s, 0), 0, __LINE__);
    check(slab_alloc(&s, 10) != NULL, __LINE__);
    check_eq((uintmax_t)slab_free_count(&s, 1), 7, __LINE__); /* served by the 32-byte class */
}

static void test_free_routes_to_owning_class(void) {
    slab_t s;
    if (!check(slab_init(&s, s_mem, sizeof s_mem, kCounts), __LINE__)) return;
    void *small = slab_alloc(&s, 16);
    void *big = slab_alloc(&s, 100);
    if (!check(small && big, __LINE__)) return;
    check(slab_free(&s, big), __LINE__);
    check_eq((uintmax_t)slab_free_count(&s, 3), 2, __LINE__);
    check(slab_free(&s, small), __LINE__);
    check_eq((uintmax_t)slab_free_count(&s, 0), 8, __LINE__);
    check(!slab_free(&s, (uint8_t *)big + 4), __LINE__); /* inside a block, not its start */
    check(!slab_free(&s, s_mem + 4000), __LINE__);       /* beyond all classes */
}

int main(void) {
    run("init checks capacity", test_init_checks_capacity);
    run("smallest fitting class", test_smallest_fitting_class);
    run("fallback to larger class", test_fallback_to_larger_class);
    run("free routes to owning class", test_free_routes_to_owning_class);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
