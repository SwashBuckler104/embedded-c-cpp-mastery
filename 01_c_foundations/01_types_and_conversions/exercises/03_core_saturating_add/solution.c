/*
 * Solution 03 - Saturating addition without overflow
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint16_t sat_add_u16(uint16_t a, uint16_t b) {
    int sum = a + b; /* computed in int: at most 131070, no overflow */
    return sum > UINT16_MAX ? (uint16_t)UINT16_MAX : (uint16_t)sum;
}

int16_t sat_add_i16(int16_t a, int16_t b) {
    int sum = a + b; /* computed in int: within [-65536, 65534] */
    if (sum > INT16_MAX) {
        return INT16_MAX;
    }
    if (sum < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)sum;
}

int32_t sat_add_i32(int32_t a, int32_t b) {
    /* Check before adding: the subtraction on the right can't overflow
     * because b has the matching sign. */
    if (b > 0 && a > INT32_MAX - b) {
        return INT32_MAX;
    }
    if (b < 0 && a < INT32_MIN - b) {
        return INT32_MIN;
    }
    return a + b;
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

static void test_u16_normal_and_clamped(void) {
    check_eq((uintmax_t)sat_add_u16(1000, 2000), 3000, __LINE__);
    check_eq((uintmax_t)sat_add_u16(65535, 0), 65535, __LINE__);
    check_eq((uintmax_t)sat_add_u16(65535, 1), 65535, __LINE__);
    check_eq((uintmax_t)sat_add_u16(40000, 40000), 65535, __LINE__);
    check_eq((uintmax_t)sat_add_u16(0, 0), 0, __LINE__);
}

static void test_i16_both_directions(void) {
    check_eq((uintmax_t)sat_add_i16(100, -300), (uintmax_t)((int16_t)-200), __LINE__);
    check_eq((uintmax_t)sat_add_i16(INT16_MAX, 1), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)sat_add_i16(30000, 30000), (uintmax_t)INT16_MAX, __LINE__);
    check_eq((uintmax_t)sat_add_i16(INT16_MIN, -1), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)sat_add_i16(-30000, -30000), (uintmax_t)INT16_MIN, __LINE__);
    check_eq((uintmax_t)sat_add_i16(INT16_MAX, INT16_MIN), (uintmax_t)((int16_t)-1), __LINE__);
}

static void test_i32_normal(void) {
    check_eq((uintmax_t)sat_add_i32(5, 7), 12, __LINE__);
    check_eq((uintmax_t)sat_add_i32(-5, 7), 2, __LINE__);
    check_eq((uintmax_t)sat_add_i32(INT32_MAX, INT32_MIN), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)sat_add_i32(INT32_MAX - 10, 10), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)sat_add_i32(INT32_MIN + 10, -10), (uintmax_t)INT32_MIN, __LINE__);
}

static void test_i32_clamps_without_overflow(void) {
    /* UBSan reports any signed overflow on these as a runtime error. */
    check_eq((uintmax_t)sat_add_i32(INT32_MAX, 1), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)sat_add_i32(INT32_MAX, INT32_MAX), (uintmax_t)INT32_MAX, __LINE__);
    check_eq((uintmax_t)sat_add_i32(INT32_MIN, -1), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)sat_add_i32(INT32_MIN, INT32_MIN), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)sat_add_i32(2000000000, 2000000000), (uintmax_t)INT32_MAX, __LINE__);
}

int main(void) {
    run("u16 normal and clamped", test_u16_normal_and_clamped);
    run("i16 both directions", test_i16_both_directions);
    run("i32 normal", test_i32_normal);
    run("i32 clamps without overflow", test_i32_clamps_without_overflow);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
