/*
 * Exercise 08 - interview (20-30 min) - Integer division and modulo done right
 *
 * C's / truncates toward zero and % takes the sign of the dividend. That's rarely what firmware
 * wants: buffer counts round up, ring indices must stay non-negative after a negative offset,
 * and sensor scaling should round to nearest. Implement:
 *
 *     // ceil(a / b), b > 0, no overflow for any a
 *     uint32_t div_ceil_u32(uint32_t a, uint32_t b);
 *     // a / b rounded to nearest, halves up, b > 0, no overflow
 *     uint32_t div_round_u32(uint32_t a, uint32_t b);
 *     // floor(a / b), b != 0, never called with (INT32_MIN, -1)
 *     int32_t  div_floor_i32(int32_t a, int32_t b);
 *     // i mod n in [0, n), n > 0, any i
 *     uint32_t wrap_index(int32_t i, uint32_t n);
 *
 * Typical uses: div_ceil_u32(bytes, 64) DMA bursts, div_round_u32(raw * 3300, 4095) ADC to mV,
 * wrap_index(head - 3, CAP) to look three samples back in a ring buffer.
 *
 * RULES
 *   - No floating point and no 64-bit types.
 *   - No undefined behaviour or wraparound for any allowed input (including UINT32_MAX and
 *     INT32_MIN).
 *
 *   Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

/* TODO: the textbook versions below overflow, truncate or go negative. */

uint32_t div_ceil_u32(uint32_t a, uint32_t b) { return (a + b - 1u) / b; }

uint32_t div_round_u32(uint32_t a, uint32_t b) { return (a + b / 2u) / b; }

int32_t div_floor_i32(int32_t a, int32_t b) { return a / b; }

uint32_t wrap_index(int32_t i, uint32_t n) {
    int32_t r = i % (int32_t)n;
    return (uint32_t)r;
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

static void test_div_ceil(void) {
    check_eq((uintmax_t)div_ceil_u32(0, 64), 0, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(1, 64), 1, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(64, 64), 1, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(65, 64), 2, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(UINT32_MAX, 2), 2147483648u, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(UINT32_MAX, UINT32_MAX), 1, __LINE__);
    check_eq((uintmax_t)div_ceil_u32(UINT32_MAX - 1, UINT32_MAX), 1, __LINE__);
}

static void test_div_round(void) {
    check_eq((uintmax_t)div_round_u32(7, 2), 4, __LINE__);  /* 3.5 rounds up */
    check_eq((uintmax_t)div_round_u32(5, 3), 2, __LINE__);  /* 1.67 */
    check_eq((uintmax_t)div_round_u32(4, 3), 1, __LINE__);  /* 1.33 */
    check_eq((uintmax_t)div_round_u32(10, 4), 3, __LINE__); /* 2.5 */
    check_eq((uintmax_t)div_round_u32(9, 4), 2, __LINE__);  /* 2.25 */
    check_eq((uintmax_t)div_round_u32(UINT32_MAX, UINT32_MAX), 1, __LINE__);
    check_eq((uintmax_t)div_round_u32(UINT32_MAX, 2), 2147483648u, __LINE__);   /* x.5 rounds up */
    check_eq((uintmax_t)div_round_u32(UINT32_MAX - 1, UINT32_MAX), 1, __LINE__); /* 0.99999 */
    check_eq((uintmax_t)div_round_u32(2147483647u, UINT32_MAX), 0, __LINE__); /* under a half */
    check_eq((uintmax_t)div_round_u32(2147483648u, UINT32_MAX), 1, __LINE__); /* over a half */
}

static void test_div_floor(void) {
    check_eq((uintmax_t)div_floor_i32(7, 2), 3, __LINE__);
    check_eq((uintmax_t)div_floor_i32(-7, 2), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)div_floor_i32(7, -2), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)div_floor_i32(-7, -2), 3, __LINE__);
    check_eq((uintmax_t)div_floor_i32(-8, 2), (uintmax_t)(-4), __LINE__);
    check_eq((uintmax_t)div_floor_i32(INT32_MIN, 1), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)div_floor_i32(INT32_MIN, 2), (uintmax_t)(-1073741824), __LINE__);
    check_eq((uintmax_t)div_floor_i32(INT32_MAX, -2), (uintmax_t)(-1073741824), __LINE__);
    check_eq((uintmax_t)div_floor_i32(-1, INT32_MAX), (uintmax_t)(-1), __LINE__);
}

static void test_wrap_index_always_in_range(void) {
    check_eq((uintmax_t)wrap_index(0, 8), 0, __LINE__);
    check_eq((uintmax_t)wrap_index(9, 8), 1, __LINE__);
    check_eq((uintmax_t)wrap_index(-1, 8), 7, __LINE__);
    check_eq((uintmax_t)wrap_index(-3, 8), 5, __LINE__);
    check_eq((uintmax_t)wrap_index(-8, 8), 0, __LINE__);
    check_eq((uintmax_t)wrap_index(-9, 8), 7, __LINE__);
    check_eq((uintmax_t)wrap_index(-7, 3), 2, __LINE__);
    check_eq((uintmax_t)wrap_index(INT32_MIN, 8), 0, __LINE__);
    /* -2147483648 = -715827883 * 3 + 1 */
    check_eq((uintmax_t)wrap_index(INT32_MIN, 3), 1, __LINE__);
    check_eq((uintmax_t)wrap_index(INT32_MAX, 3), 1, __LINE__);
    check_eq((uintmax_t)wrap_index(-5, UINT32_MAX), (uintmax_t)(UINT32_MAX - 5), __LINE__);
    check_eq((uintmax_t)wrap_index(123, 1), 0, __LINE__);
}

int main(void) {
    run("div ceil", test_div_ceil);
    run("div round", test_div_round);
    run("div floor", test_div_floor);
    run("wrap index always in range", test_wrap_index_always_in_range);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. ceil(a / b) == a / b + (a % b != 0). That can't overflow.
 *
 * 2. Round to nearest: add 1 when the remainder is at least half of b. Compare a % b >= b - b / 2
 *    (which is ceil(b / 2)) instead of 2 * (a % b) >= b, which can overflow.
 *
 * 3. Floor division: start from truncating q = a / b and r = a % b. If r != 0 and r and b have
 *    opposite signs, subtract 1. For wrap_index, convert carefully: for negative i, the magnitude
 *    0u - (uint32_t)i is defined for all i; compute m = magnitude % n, and the answer is m == 0 ?
 *    0 : n - m.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is (a + b - 1) / b a bug for a near UINT32_MAX?
 *   - What does -7 % 3 give in C? In Python? Which one does wrap_index match?
 *   - How would you compute wrap_index when n is a power of two?
 */
