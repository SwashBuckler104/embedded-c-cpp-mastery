/*
 * Exercise 02 - warm-up (10-15 min) - A stack allocator with markers
 *
 * An arena with LIFO frees: take a marker (the current offset), allocate freely, then roll back
 * to the marker to free everything allocated since in one step. A recursive planner or a nested
 * processing stage uses it like a second call stack, but for big buffers.
 *
 *     typedef struct { uint8_t *base; size_t cap; size_t top; size_t high_water; } stack_alloc_t;
 *     typedef size_t stack_marker_t;
 *
 *     void   stack_init(stack_alloc_t *s, void *mem, size_t cap);
 *     void  *stack_push(stack_alloc_t *s, size_t size, size_t align); // NULL if full
 *     stack_marker_t stack_mark(const stack_alloc_t *s);
 *     // Roll back to an earlier marker. Ignores markers above the current top (stale).
 *     void   stack_release(stack_alloc_t *s, stack_marker_t m);
 *     size_t stack_high_water(const stack_alloc_t *s);   // peak top ever reached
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
    size_t top;
    size_t high_water;
} stack_alloc_t;
typedef size_t stack_marker_t;

/* ===================== YOUR CODE ===================== */

void stack_init(stack_alloc_t *s, void *mem, size_t cap) {
    s->base = mem;
    s->cap = cap;
    s->top = 0;
    s->high_water = 0;
}

void *stack_push(stack_alloc_t *s, size_t size, size_t align) {
    (void)s;
    (void)size;
    (void)align;
    return NULL; /* TODO */
}

stack_marker_t stack_mark(const stack_alloc_t *s) {
    (void)s;
    return 0; /* TODO */
}

void stack_release(stack_alloc_t *s, stack_marker_t m) {
    (void)s;
    (void)m; /* TODO */
}

size_t stack_high_water(const stack_alloc_t *s) {
    (void)s;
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

static _Alignas(16) uint8_t s_mem[512];

static void test_nested_scopes_roll_back(void) {
    stack_alloc_t s;
    stack_init(&s, s_mem, sizeof s_mem);
    void *outer = stack_push(&s, 100, 8);
    if (!check(outer != NULL, __LINE__)) return;
    const stack_marker_t m1 = stack_mark(&s);
    void *inner1 = stack_push(&s, 200, 8);
    const stack_marker_t m2 = stack_mark(&s);
    void *inner2 = stack_push(&s, 50, 8);
    if (!check(inner1 && inner2, __LINE__)) return;
    stack_release(&s, m2);
    check_ptr(stack_push(&s, 50, 8), inner2, __LINE__); /* same space again */
    stack_release(&s, m1);
    check_ptr(stack_push(&s, 8, 8), inner1, __LINE__);
    check(stack_high_water(&s) >= 100u + 200u + 50u, __LINE__);
}

static void test_stale_marker_ignored_and_full(void) {
    stack_alloc_t s;
    stack_init(&s, s_mem, 64);
    const stack_marker_t m = stack_mark(&s);
    if (!check(stack_push(&s, 40, 1) != NULL, __LINE__)) return;
    const stack_marker_t later = stack_mark(&s);
    stack_release(&s, m);
    stack_release(&s, later); /* above top now: must not "grow" the stack */
    check_eq((uintmax_t)stack_mark(&s), 0, __LINE__);
    check(stack_push(&s, 65, 1) == NULL, __LINE__);
    check_eq((uintmax_t)stack_high_water(&s), 40, __LINE__);
}

int main(void) {
    run("nested scopes roll back", test_nested_scopes_roll_back);
    run("stale marker ignored and full", test_stale_marker_ignored_and_full);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The push logic is the bump arena's. A marker is just the value of top.
 *
 * 2. Releasing to a marker greater than top would "allocate" memory without a push. Ignore it.
 *
 * 3. Record high_water on every successful push. It tells you how big the region really needs to
 *    be, the same idea as stack painting.
 */
