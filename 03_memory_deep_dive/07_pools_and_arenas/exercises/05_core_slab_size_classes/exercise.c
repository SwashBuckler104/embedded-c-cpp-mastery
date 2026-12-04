/*
 * Exercise 05 - core (30-40 min) - A slab allocator with size classes
 *
 * One pool per size class gives malloc-like flexibility with pool determinism: a 20-byte
 * request is served from the 32-byte class. Internal fragmentation is bounded (less than 2× for
 * power-of-two classes), external fragmentation is zero, and every operation is O(1). The Linux
 * kernel's kmalloc caches and many RTOS "partition" allocators work this way.
 *
 *      classes:   16 B x n0 | 32 B x n1 | 64 B x n2 | 128 B x n3      carved from one region
 *      alloc(20) -> 32-byte class (or the next larger class with a free block)
 *      free(p)   -> which class? decided by the address range p falls in
 *
 *     #define SLAB_CLASSES 4   // block sizes 16, 32, 64, 128
 *     typedef struct {
 *         void *head;
 *         uint8_t *start;
 *         uint8_t *end;
 *         size_t block_size;
 *         size_t free_count;
 *     } slab_class_t;
 *     typedef struct { slab_class_t cls[SLAB_CLASSES]; } slab_t;
 *
 *     // counts[i] blocks for class i. false if they don't fit in mem_size or mem is not
 *     // 16-aligned.
 *     bool   slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]);
 *     void  *slab_alloc(slab_t *s, size_t size);   // NULL for 0, > 128, or nothing free
 *     // false if p belongs to no class (or is misaligned)
 *     bool   slab_free(slab_t *s, void *p);
 *     size_t slab_free_count(const slab_t *s, unsigned cls);
 *
 * RULES
 *   - Pick the smallest class that fits. If it's exhausted, fall back to the next larger class.
 *   - Each class is an in-place free list (exercise 03), laid out back to back from mem.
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

/* ===================== YOUR CODE ===================== */

bool slab_init(slab_t *s, void *mem, size_t mem_size, const size_t counts[SLAB_CLASSES]) {
    (void)s;
    (void)mem;
    (void)mem_size;
    (void)counts;
    return false; /* TODO */
}

void *slab_alloc(slab_t *s, size_t size) {
    (void)s;
    (void)size;
    return NULL; /* TODO */
}

bool slab_free(slab_t *s, void *p) {
    (void)s;
    (void)p;
    return false; /* TODO */
}

size_t slab_free_count(const slab_t *s, unsigned cls) {
    (void)s;
    (void)cls;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Write init_class, class_alloc and class_free for one class, then loop over the classes.
 *
 * 2. slab_free: find the class whose [start, end) contains p, and check (p - start) % block_size
 *    == 0.
 *
 * 3. Laying the classes out back to back from a 16-aligned base keeps every block 16-aligned,
 *    because each class occupies a multiple of 16 bytes.
 *
 * FOLLOW-UP QUESTIONS
 *   - How would you pick the class counts for a real system? (Measure the high-water mark per
 *     class under worst-case load. Exercise 04's counters help.)
 *   - What if one class runs dry while another sits idle? (Fallback, as here, or rebalancing at
 *     init.)
 */
