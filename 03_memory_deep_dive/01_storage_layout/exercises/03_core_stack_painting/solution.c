/*
 * Solution 03 - Measure stack usage by painting
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define STACK_PAINT 0xA5A5A5A5u

/* ===================== SOLUTION ===================== */

void stack_paint(uint32_t *lo, uint32_t *hi) {
    for (uint32_t *p = lo; p < hi; p++) {
        *p = STACK_PAINT;
    }
}

size_t stack_free_bytes(const uint32_t *lo, const uint32_t *hi) {
    const uint32_t *p = lo;
    while (p < hi && *p == STACK_PAINT) {
        p++;
    }
    return (size_t)(p - lo) * sizeof(uint32_t);
}

size_t stack_high_water_bytes(const uint32_t *lo, const uint32_t *hi) {
    return (size_t)(hi - lo) * sizeof(uint32_t) - stack_free_bytes(lo, hi);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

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

enum { WORDS = 64 };

/* Simulate a call chain that used `bytes` from the top of the stack. */
static void use_stack(uint32_t *lo, uint32_t *hi, size_t bytes) {
    for (uint32_t *p = hi; p > lo && (size_t)(hi - p) * 4u < bytes;) {
        *--p = 0x12345678u;
    }
}

static void test_fresh_stack_is_all_free(void) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    for (int i = 0; i < WORDS; i++) {
        check_eq((uintmax_t)stack[i], (uintmax_t)STACK_PAINT, __LINE__);
    }
    check_eq((uintmax_t)stack_free_bytes(stack, stack + WORDS), (uintmax_t)(WORDS * 4), __LINE__);
    check_eq((uintmax_t)stack_high_water_bytes(stack, stack + WORDS), 0, __LINE__);
}

static void test_partial_use(void) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    use_stack(stack, stack + WORDS, 100); /* 25 words */
    check_eq((uintmax_t)stack_high_water_bytes(stack, stack + WORDS), 100, __LINE__);
    check_eq((uintmax_t)stack_free_bytes(stack, stack + WORDS), (uintmax_t)(WORDS * 4 - 100),
             __LINE__);
}

static void test_high_water_is_the_deepest_point(void) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    use_stack(stack, stack + WORDS, 200);
    /* later, shallower calls rewrite the top: the deep mark must persist */
    use_stack(stack, stack + WORDS, 40);
    check_eq((uintmax_t)stack_high_water_bytes(stack, stack + WORDS), 200, __LINE__);
}

static void test_fully_used_and_empty_range(void) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    use_stack(stack, stack + WORDS, WORDS * 4);
    check_eq((uintmax_t)stack_free_bytes(stack, stack + WORDS), 0, __LINE__);
    check_eq((uintmax_t)stack_high_water_bytes(stack, stack + WORDS), (uintmax_t)(WORDS * 4),
             __LINE__);
    check_eq((uintmax_t)stack_free_bytes(stack, stack), 0, __LINE__);
}

int main(void) {
    run("fresh stack is all free", test_fresh_stack_is_all_free);
    run("partial use", test_partial_use);
    run("high water is the deepest point", test_high_water_is_the_deepest_point);
    run("fully used and empty range", test_fully_used_and_empty_range);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
