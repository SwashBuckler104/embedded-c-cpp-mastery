/*
 * Exercise 04 - core (20 min) - Compute a buffer size without overflow
 *
 * A log recorder allocates storage for count records of record_size bytes plus a fixed header
 * (all values come from a configuration file, so treat them as untrusted). The classic bug is
 * count * record_size + header wrapping around to a small number: the allocation succeeds, and
 * the copy that follows overruns it. That exact pattern has caused many real vulnerabilities.
 *
 *     // Returns true and stores the total in *out if it fits in size_t.
 *     // Returns false (and leaves *out unchanged) if any step would overflow.
 *     bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out);
 *
 * RULES
 *   - Unsigned overflow is not UB, but it is still wrong here: detect it.
 *   - Don't use __builtin_mul_overflow or a wider integer type. Use division and subtraction.
 *   - count == 0 or record_size == 0 is valid (the total is just header).
 *
 *   Expected complexity: O(1).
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

/* ===================== YOUR CODE ===================== */

bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out) {
    /* TODO: detect overflow in both the multiply and the add */
    *out = count * record_size + header;
    return true;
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

static void test_normal_sizes(void) {
    size_t n = 0;
    check(buffer_bytes(100, 16, 64, &n), __LINE__);
    check_eq((uintmax_t)n, 1664, __LINE__);
    check(buffer_bytes(0, 16, 64, &n), __LINE__);
    check_eq((uintmax_t)n, 64, __LINE__);
    check(buffer_bytes(SIZE_MAX, 0, 8, &n), __LINE__);
    check_eq((uintmax_t)n, 8, __LINE__);
}

static void test_exact_limits_fit(void) {
    size_t n = 0;
    check(buffer_bytes(SIZE_MAX, 1, 0, &n), __LINE__);
    check_eq((uintmax_t)n, (uintmax_t)SIZE_MAX, __LINE__);
    check(buffer_bytes(SIZE_MAX / 2, 2, 1, &n), __LINE__);
    check_eq((uintmax_t)n, (uintmax_t)SIZE_MAX, __LINE__); /* (2^64-1)/2*2 + 1 == 2^64-1 */
    check(buffer_bytes(0, 0, SIZE_MAX, &n), __LINE__);
    check_eq((uintmax_t)n, (uintmax_t)SIZE_MAX, __LINE__);
}

static void test_multiply_overflow_rejected(void) {
    size_t n = 1234;
    /* the product is exactly 2^64, which wraps to 0 */
    check(!buffer_bytes(SIZE_MAX / 2 + 1, 2, 0, &n), __LINE__);
    check(!buffer_bytes((size_t)1 << 33, (size_t)1 << 31, 16, &n), __LINE__);
    check_eq((uintmax_t)n, 1234, __LINE__); /* untouched on failure */
}

static void test_add_overflow_rejected(void) {
    size_t n = 1234;
    check(!buffer_bytes(SIZE_MAX, 1, 1, &n), __LINE__);
    check(!buffer_bytes(1, SIZE_MAX - 10, 11, &n), __LINE__);
    check_eq((uintmax_t)n, 1234, __LINE__);
}

int main(void) {
    run("normal sizes", test_normal_sizes);
    run("exact limits fit", test_exact_limits_fit);
    run("multiply overflow rejected", test_multiply_overflow_rejected);
    run("add overflow rejected", test_add_overflow_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. a * b overflows exactly when b != 0 && a > SIZE_MAX / b.
 *
 * 2. x + h overflows exactly when x > SIZE_MAX - h.
 *
 * 3. Check the multiply first, then the add on the product. calloc(count, size) does the multiply
 *    check for you, which is one good reason to prefer it over malloc(count * size).
 */
