/*
 * Exercise 06 - core (10 min) - Find the bug: `memcmp` that sorts 0x80 before 0x01
 *
 * A firmware image manager sorts version blobs with this home-grown memcmp. It sorts correctly
 * for ASCII, but places a blob starting with 0x80 before one starting with 0x01. memcmp must
 * compare bytes as unsigned char. Fix exercise.c.
 *
 *     // <0, 0 or >0 as the first differing byte of a (as unsigned char) is less than,
 *     // equal to or greater than b's.
 *     int my_memcmp(const void *a, const void *b, size_t n);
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
#include <string.h>

/* ===================== YOUR CODE ===================== */

int my_memcmp(const void *a, const void *b, size_t n) {
    const char *pa = a;
    const char *pb = b;
    for (size_t i = 0; i < n; i++) {
        if (pa[i] != pb[i]) {
            return pa[i] - pb[i];
        }
    }
    return 0;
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

static int sign(int x) { return (x > 0) - (x < 0); }

static void test_high_bytes_compare_unsigned(void) {
    const unsigned char hi[1] = {0x80};
    const unsigned char lo[1] = {0x01};
    check(my_memcmp(hi, lo, 1) > 0, __LINE__);
    check(my_memcmp(lo, hi, 1) < 0, __LINE__);
    const unsigned char ff[1] = {0xFF};
    const unsigned char zero[1] = {0x00};
    check(my_memcmp(ff, zero, 1) > 0, __LINE__);
}

static void test_sign_matches_libc_for_all_byte_pairs(void) {
    for (unsigned x = 0; x < 256; x++) {
        for (unsigned y = 0; y < 256; y += 3) {
            const unsigned char a[2] = {7, (unsigned char)x};
            const unsigned char b[2] = {7, (unsigned char)y};
            if (sign(my_memcmp(a, b, 2)) != sign(memcmp(a, b, 2))) {
                check_eq((uintmax_t)sign(my_memcmp(a, b, 2)), (uintmax_t)sign(memcmp(a, b, 2)),
                         __LINE__);
                return;
            }
        }
    }
}

static void test_equal_and_empty(void) {
    check_eq((uintmax_t)my_memcmp("abc", "abc", 3), 0, __LINE__);
    check_eq((uintmax_t)my_memcmp("abc", "abd", 0), 0, __LINE__);
}

int main(void) {
    run("high bytes compare unsigned", test_high_bytes_compare_unsigned);
    run("sign matches libc for all byte pairs", test_sign_matches_libc_for_all_byte_pairs);
    run("equal and empty", test_equal_and_empty);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Is plain char signed on x86-64? On ARM (AAPCS)? What is (char)0x80 on each?
 *
 * 2. The standard specifies the comparison as unsigned char, whatever the signedness of plain
 *    char.
 *
 * 3. Once both are unsigned char, return pa[i] - pb[i]; is safe: they promote to int, and the
 *    difference lies in -255..255.
 *
 * FOLLOW-UP QUESTIONS
 *   - This bug is invisible on ARM, where plain char is unsigned, and appears when the code is
 *     unit-tested on x86. Name another bug that hides the same way.
 *   - Why must you never use memcmp to compare structs? (Padding bytes have unspecified values.)
 */
