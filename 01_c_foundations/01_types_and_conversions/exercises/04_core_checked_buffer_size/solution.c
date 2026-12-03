/*
 * Solution 04 - Compute a buffer size without overflow
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool buffer_bytes(size_t count, size_t record_size, size_t header, size_t *out) {
    if (record_size != 0 && count > SIZE_MAX / record_size) {
        return false; /* count * record_size would wrap */
    }
    size_t body = count * record_size;
    if (body > SIZE_MAX - header) {
        return false; /* body + header would wrap */
    }
    *out = body + header;
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
