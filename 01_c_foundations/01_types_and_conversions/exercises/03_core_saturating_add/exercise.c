/*
 * Exercise 03 - core (20 min) - Saturating addition without overflow
 *
 * Control loops add error terms, integrator states and sensor offsets. When a sum would
 * overflow, wrapping from +32767 to -32768 turns "full throttle forward" into "full throttle
 * reverse". Saturating arithmetic clamps to the type's limits instead. DSP instruction sets
 * (and Cortex-M4 QADD) do this in hardware. Write the portable C versions.
 *
 *     uint16_t sat_add_u16(uint16_t a, uint16_t b);
 *     int16_t  sat_add_i16(int16_t a, int16_t b);
 *     int32_t  sat_add_i32(int32_t a, int32_t b);   // no 64-bit types allowed
 *
 * RULES
 *   - No undefined behaviour for any input: in particular, never let a signed int32_t addition
 *     overflow (UBSan checks this).
 *   - sat_add_i32 must not use int64_t or any wider type. The 16-bit versions may use int.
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

uint16_t sat_add_u16(uint16_t a, uint16_t b) {
    /* TODO: clamp to UINT16_MAX instead of wrapping */
    return (uint16_t)(a + b);
}

int16_t sat_add_i16(int16_t a, int16_t b) {
    /* TODO: clamp to [INT16_MIN, INT16_MAX] */
    return (int16_t)(a + b);
}

int32_t sat_add_i32(int32_t a, int32_t b) {
    /* TODO: clamp without ever overflowing (and without int64_t) */
    (void)b;
    return a;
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

/*
 * HINTS (read one at a time)
 *
 * 1. For the 16-bit versions, promotion helps: a + b is computed in int, which can't overflow for
 *    16-bit operands. Compare the int result against the limits, then cast.
 *
 * 2. For int32_t, test before adding. Overflow is only possible when both have the same sign: b >
 *    0 && a > INT32_MAX - b or b < 0 && a < INT32_MIN - b.
 *
 * 3. GCC and Clang also offer __builtin_add_overflow(a, b, &r), which compiles to an add plus a
 *    flag check. Know it exists, but be able to write the portable form.
 */
