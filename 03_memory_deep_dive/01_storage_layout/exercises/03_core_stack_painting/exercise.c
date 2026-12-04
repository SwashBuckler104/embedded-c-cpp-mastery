/*
 * Exercise 03 - core (20 min) - Measure stack usage by painting
 *
 * How big must a task's stack be? Static analysis (-fstack-usage, call-graph tools) gives an
 * upper bound when there's no recursion or function pointers. The empirical method is stack
 * painting: fill the stack with a known pattern at start-up, run the worst-case scenario, then
 * find the deepest word that no longer holds the pattern. FreeRTOS's
 * uxTaskGetStackHighWaterMark works exactly like this.
 *
 * The stack grows down: it starts at hi and is consumed toward lo.
 *
 *      lo (stack limit)                                        hi (initial SP)
 *      [A5A5A5A5][A5A5A5A5][A5A5A5A5][ used ][ used ][ used ][ used ]
 *       <------ never touched -------><------- high-water mark ----->
 *
 *     #define STACK_PAINT 0xA5A5A5A5u
 *     void   stack_paint(uint32_t *lo, uint32_t *hi);                 // fill [lo, hi)
 *     // Bytes used at the deepest point: from hi down to the lowest overwritten word.
 *     size_t stack_high_water_bytes(const uint32_t *lo, const uint32_t *hi);
 *     // Bytes never touched (the safety margin): from lo up to the first overwritten word.
 *     size_t stack_free_bytes(const uint32_t *lo, const uint32_t *hi);
 *
 * RULES
 *   - stack_free_bytes + stack_high_water_bytes == (hi - lo) * 4 always.
 *   - Scan from the lo end: that's O(free words), and it's what makes the check cheap enough to
 *     run in an idle hook.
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

#define STACK_PAINT 0xA5A5A5A5u

/* ===================== YOUR CODE ===================== */

void stack_paint(uint32_t *lo, uint32_t *hi) {
    (void)lo;
    (void)hi; /* TODO */
}

size_t stack_high_water_bytes(const uint32_t *lo, const uint32_t *hi) {
    (void)lo;
    (void)hi;
    return 0; /* TODO */
}

size_t stack_free_bytes(const uint32_t *lo, const uint32_t *hi) {
    (void)lo;
    (void)hi;
    return 0; /* TODO */
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Walk p from lo upward while p < hi && *p == STACK_PAINT. The count of words passed is the
 *    free space.
 *
 * 2. A local variable that happens to contain 0xA5A5A5A5 makes the measurement slightly
 *    optimistic. Why is that acceptable?
 *
 * 3. On the target you'd paint from the reset handler, before any function call uses the stack,
 *    and leave the top few words alone because the handler's own frame is in use.
 *
 * FOLLOW-UP QUESTIONS
 *   - Name three other stack-overflow detection mechanisms (a canary word at the limit checked in
 *     the context switch, an MPU guard region, the ARMv8-M MSPLIM/PSPLIM registers). What does
 *     each catch, and when?
 *   - Why can't painting detect an overflow that already corrupted a neighbour?
 */
