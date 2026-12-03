/*
 * Exercise 08 - interview (15-25 min) - Average two integers without overflow
 *
 * "Write a function that returns the average of two integers." The obvious (a + b) / 2
 * overflows when both are large. That exact bug sat in a widely used binary-search
 * implementation for years. Write three versions, all without any type wider than the inputs
 * (no uint64_t, no int64_t, no long):
 *
 *     uint32_t avg_u32(uint32_t a, uint32_t b);   // floor((a + b) / 2)
 *     size_t   midpoint(size_t lo, size_t hi);    // lo <= hi: floor((lo + hi) / 2)
 *     int32_t  avg_i32(int32_t a, int32_t b);     // exact (a + b) / 2 truncated toward zero,
 *                                                 // as if a + b could not overflow
 *
 * RULES
 *   - Correct for every input, including UINT32_MAX, SIZE_MAX, INT32_MIN and INT32_MAX.
 *   - No undefined behaviour (UBSan checks signed overflow).
 *
 *   Expected complexity: O(1).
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

/* ===================== YOUR CODE ===================== */

/* TODO: these are the textbook versions. Every one of them overflows. */

uint32_t avg_u32(uint32_t a, uint32_t b) { return (a + b) / 2u; }

size_t midpoint(size_t lo, size_t hi) { return (lo + hi) / 2u; }

int32_t avg_i32(int32_t a, int32_t b) {
    /* (a + b) / 2 would be UB on overflow; this stub avoids the UB by
     * wrapping in unsigned arithmetic, so the checks fail instead of crashing. */
    uint32_t sum = (uint32_t)a + (uint32_t)b;
    return (int32_t)sum / 2;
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

static void test_avg_u32_small_and_large(void) {
    check_eq((uintmax_t)avg_u32(2, 4), 3, __LINE__);
    check_eq((uintmax_t)avg_u32(3, 4), 3, __LINE__);
    check_eq((uintmax_t)avg_u32(4, 3), 3, __LINE__);
    check_eq((uintmax_t)avg_u32(UINT32_MAX, UINT32_MAX), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)avg_u32(UINT32_MAX, UINT32_MAX - 1), (uintmax_t)(UINT32_MAX - 1), __LINE__);
    check_eq((uintmax_t)avg_u32(UINT32_MAX, 0), (uintmax_t)(UINT32_MAX / 2), __LINE__);
    check_eq((uintmax_t)avg_u32(0x80000000u, 0x80000002u), 0x80000001u, __LINE__);
}

static void test_midpoint_never_overflows(void) {
    check_eq((uintmax_t)midpoint(0, 10), 5, __LINE__);
    check_eq((uintmax_t)midpoint(3, 4), 3, __LINE__);
    check_eq((uintmax_t)midpoint(7, 7), 7, __LINE__);
    check_eq((uintmax_t)midpoint(SIZE_MAX - 2, SIZE_MAX), (uintmax_t)(SIZE_MAX - 1), __LINE__);
    const size_t want = SIZE_MAX / 2 + SIZE_MAX / 4 + 1;
    check_eq((uintmax_t)midpoint(SIZE_MAX / 2, SIZE_MAX), (uintmax_t)want, __LINE__);
}

static void test_avg_i32_truncates_toward_zero(void) {
    check_eq((uintmax_t)avg_i32(3, 4), 3, __LINE__);
    check_eq((uintmax_t)avg_i32(-3, -4), (uintmax_t)(-3), __LINE__);
    check_eq((uintmax_t)avg_i32(-3, -5), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)avg_i32(3, -4), 0, __LINE__);  /* -0.5 truncates to 0 */
    check_eq((uintmax_t)avg_i32(-7, 2), (uintmax_t)(-2), __LINE__); /* -2.5 truncates to -2 */
    check_eq((uintmax_t)avg_i32(0, 0), 0, __LINE__);
}

static void test_avg_i32_extremes(void) {
    check_eq((uintmax_t)avg_i32(INT32_MAX, INT32_MAX), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MAX, INT32_MAX - 1), (uintmax_t)(INT32_MAX - 1), __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MIN), (uintmax_t)INT32_MIN, __LINE__);
    /* -2^31 + 0.5 truncates toward zero, so up */
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MIN + 1), (uintmax_t)(INT32_MIN + 1), __LINE__);
    check_eq((uintmax_t)avg_i32(INT32_MIN, INT32_MAX), 0, __LINE__);                 /* -0.5 */
    check_eq((uintmax_t)avg_i32(2000000000, 2000000001), 2000000000, __LINE__);
}

int main(void) {
    run("avg u32 small and large", test_avg_u32_small_and_large);
    run("midpoint never overflows", test_midpoint_never_overflows);
    run("avg i32 truncates toward zero", test_avg_i32_truncates_toward_zero);
    run("avg i32 extremes", test_avg_i32_extremes);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. For unsigned values with lo <= hi, hi - lo can't wrap, and lo + (hi - lo) / 2 never exceeds
 *    hi. For avg_u32 you don't know which is larger, so order them first, or use the bitwise
 *    identity: a + b == 2 * (a & b) + (a ^ b).
 *
 * 2. For avg_i32: if the signs differ, a + b can't overflow, so compute it directly.
 *
 * 3. If the signs match, use a / 2 + b / 2 + (a % 2 + b % 2) / 2. Each x % 2 is 0 or ±1 with the
 *    sign of x, so the last term restores the lost halves, and C's truncating division gives
 *    exactly the truncated result. Try -3, -4 and 3, 4 by hand.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why lo + (hi - lo) / 2 rather than (lo + hi) / 2 in a binary search?
 *   - (a & b) + ((a ^ b) >> 1) is another floor average for unsigned values. Why does it work?
 *   - C++20 has std::midpoint. What does it return for midpoint(1, 4) vs midpoint(4, 1)?
 */
