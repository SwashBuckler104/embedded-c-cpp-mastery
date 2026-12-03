/*
 * Exercise 02 - warm-up (15 min) - Write safe utility macros
 *
 * Every firmware codebase has a util.h with a handful of macros. Write them correctly below:
 * fully parenthesised, usable in any expression context, and with each argument evaluated at
 * most once where the RULES say so.
 *
 *     // an unsigned mask with bit n set, n in 0..31
 *     #define BIT(n)
 *     // the number of elements of a true array (not a pointer)
 *     #define ARRAY_LEN(a)
 *     // reg |= m, usable as one statement: if (x) SET_BITS(r, m); else ...
 *     #define SET_BITS(reg, m)
 *     // reg &= ~m, with the same rules
 *     #define CLEAR_BITS(reg, m)
 *     // 1 if x is a power of two (x > 0), else 0
 *     #define IS_POW2(x)
 *     // x rounded up to a multiple of a, where a is a power of two
 *     #define ROUND_UP(x, a)
 *     // v limited to [lo, hi], each argument evaluated once
 *     static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi);
 *
 * RULES
 *   - BIT(n) must give an unsigned result (so BIT(31) is valid), and work for BIT(i + 1).
 *   - SET_BITS and CLEAR_BITS evaluate reg exactly once, and work as the body of an unbraced if
 *     followed by else.
 *   - clamp_u32 is a static inline function, not a macro, so its arguments are evaluated once.
 *
 *   Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Expected warning: -Wparentheses
 *   Expected warning: -Wsequence-point
 *   Expected warning (clang): -Wunsequenced
 *   The starting macros make the compiler warn. Read the warnings: they point
 *   straight at some of the bugs. Fixed macros build without any warning.
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

/* TODO: fix every one of these. Each is wrong in at least one way. */
#define BIT(n) 1u << n
#define ARRAY_LEN(a) sizeof(a) / sizeof(a[0])
#define SET_BITS(reg, m) reg = reg | m
#define CLEAR_BITS(reg, m) reg = reg & ~m
#define IS_POW2(x) x & (x - 1) == 0
#define ROUND_UP(x, a) x + a - 1 & ~(a - 1)

static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi) {
    /* TODO */
    (void)lo;
    (void)hi;
    return v;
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

static void test_bit(void) {
    int i = 2;
    check_eq((uintmax_t)BIT(0), 1u, __LINE__);
    check_eq((uintmax_t)BIT(i + 1), 8u, __LINE__);
    check_eq((uintmax_t)(~BIT(3) & 0xFFu), 0xF7u, __LINE__);
    check_eq((uintmax_t)BIT(31), 0x80000000u, __LINE__);
    check_eq((uintmax_t)(BIT(4) * 2), 32u, __LINE__);
}

static void test_array_len(void) {
    uint16_t buf[12];
    (void)buf;
    check_eq((uintmax_t)ARRAY_LEN(buf), 12, __LINE__);
    check_eq((uintmax_t)(2 * ARRAY_LEN(buf)), 24, __LINE__);
    check_eq((uintmax_t)(100 / ARRAY_LEN(buf)), 8, __LINE__); /* 100 / (24 / 2) */
}

static void test_set_and_clear_are_single_statements(void) {
    uint32_t regs[2] = {0, 0};
    int idx = 0;
    SET_BITS(regs[idx++], 0x5u); /* reg evaluated once: idx advances by one */
    check_eq((uintmax_t)idx, 1, __LINE__);
    check_eq((uintmax_t)regs[0], 0x5u, __LINE__);
    uint32_t r = 0xFFu;
    bool on = false;
    if (on)
        SET_BITS(r, 0x100u);
    else
        CLEAR_BITS(r, 0x0Fu | 0x30u);
    check_eq((uintmax_t)r, 0xC0u, __LINE__);
}

static void test_is_pow2(void) {
    check(IS_POW2(1u), __LINE__);
    check(IS_POW2(64u), __LINE__);
    check(!IS_POW2(0u), __LINE__);
    check(!IS_POW2(96u), __LINE__);
    check(IS_POW2(0x80000000u), __LINE__);
}

static void test_round_up(void) {
    check_eq((uintmax_t)ROUND_UP(0u, 8u), 0u, __LINE__);
    check_eq((uintmax_t)ROUND_UP(1u, 8u), 8u, __LINE__);
    check_eq((uintmax_t)ROUND_UP(8u, 8u), 8u, __LINE__);
    check_eq((uintmax_t)(ROUND_UP(13u, 4u) * 2u), 32u, __LINE__);
    check_eq((uintmax_t)ROUND_UP(1u + 1u, 4u), 4u, __LINE__);
}

static uint32_t calls;
static uint32_t next_value(void) {
    calls++;
    return 250u;
}

static void test_clamp_evaluates_once(void) {
    check_eq((uintmax_t)clamp_u32(5, 10, 20), 10u, __LINE__);
    check_eq((uintmax_t)clamp_u32(25, 10, 20), 20u, __LINE__);
    check_eq((uintmax_t)clamp_u32(15, 10, 20), 15u, __LINE__);
    calls = 0;
    check_eq((uintmax_t)clamp_u32(next_value(), 0, 100), 100u, __LINE__);
    check_eq((uintmax_t)calls, 1u, __LINE__);
}

int main(void) {
    run("bit", test_bit);
    run("array len", test_array_len);
    run("set and clear are single statements", test_set_and_clear_are_single_statements);
    run("is pow2", test_is_pow2);
    run("round up", test_round_up);
    run("clamp evaluates once", test_clamp_evaluates_once);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. #define BIT(n) (1u << (n)). The parentheses around n matter for BIT(i + 1), and the outer
 *    ones for ~BIT(3).
 *
 * 2. ((reg) |= (m)) is a single expression, so it's already safe as a statement and evaluates reg
 *    once. The do { } while (0) idiom is for macros that need several statements.
 *
 * 3. IS_POW2(x): ((x) != 0 && ((x) & ((x) - 1)) == 0). That uses x three times, so state in the
 *    header that the argument must have no side effects (or make it an inline function too).
 */
