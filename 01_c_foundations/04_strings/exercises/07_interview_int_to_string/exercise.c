/*
 * Exercise 07 - interview (20 min) - Integer to string (itoa) without the library
 *
 * "Implement itoa." It's asked constantly because it tests digit arithmetic, buffer bounds and
 * the INT32_MIN corner case in five minutes of code. Implement a bounded version that also
 * supports bases 2 to 16:
 *
 *     // Write v in the given base (2..16, lower-case digits, '-' for negatives) into
 *     // buf. Returns the number of characters written (excluding '\0'), or -1 if the
 *     // result plus its terminator doesn't fit in size bytes or the base is invalid,
 *     // in which case buf is left unchanged.
 *     int i32_to_str(int32_t v, unsigned base, char *buf, size_t size);
 *
 * RULES
 *   - No snprintf, sprintf or itoa. No heap.
 *   - Correct for INT32_MIN without undefined behaviour (-INT32_MIN overflows).
 *   - Don't write anything to buf unless the whole result fits.
 *
 *   Expected complexity: O(number of digits).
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

int i32_to_str(int32_t v, unsigned base, char *buf, size_t size) {
    /* TODO */
    (void)v;
    (void)base;
    (void)buf;
    (void)size;
    return -1;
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static const char *conv(int32_t v, unsigned base) {
    static char buf[40];
    memset(buf, '#', sizeof buf);
    buf[sizeof buf - 1] = '\0'; /* keep it a string even if nothing is written */
    int n = i32_to_str(v, base, buf, sizeof buf);
    check(n >= 0, __LINE__);
    if (n < 0) {
        return "(failed)";
    }
    check_eq((uintmax_t)((size_t)n), (uintmax_t)strlen(buf), __LINE__);
    return buf;
}

static void test_decimal(void) {
    check_str(conv(0, 10), "0", __LINE__);
    check_str(conv(7, 10), "7", __LINE__);
    check_str(conv(-7, 10), "-7", __LINE__);
    check_str(conv(1234567, 10), "1234567", __LINE__);
    check_str(conv(INT32_MAX, 10), "2147483647", __LINE__);
    check_str(conv(INT32_MIN, 10), "-2147483648", __LINE__);
}

static void test_other_bases(void) {
    check_str(conv(255, 16), "ff", __LINE__);
    check_str(conv(-255, 16), "-ff", __LINE__);
    check_str(conv(5, 2), "101", __LINE__);
    check_str(conv(INT32_MIN, 2), "-10000000000000000000000000000000", __LINE__);
    check_str(conv(INT32_MIN, 16), "-80000000", __LINE__);
    check_str(conv(64, 8), "100", __LINE__);
    check_str(conv(35, 12), "2b", __LINE__);
}

static void test_exact_fit_and_too_small(void) {
    char buf[5];
    memset(buf, '#', sizeof buf);
    check_eq((uintmax_t)i32_to_str(-123, 10, buf, 5), 4, __LINE__); /* "-123" + '\0' fits exactly */
    check_str(buf, "-123", __LINE__);
    memset(buf, '#', sizeof buf);
    check_eq((uintmax_t)i32_to_str(12345, 10, buf, 5), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)buf[0], '#', __LINE__); /* untouched */
    check_eq((uintmax_t)i32_to_str(0, 10, buf, 1), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)i32_to_str(0, 10, buf, 0), (uintmax_t)(-1), __LINE__);
}

static void test_invalid_base(void) {
    char buf[8] = "keep";
    check_eq((uintmax_t)i32_to_str(10, 1, buf, sizeof buf), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)i32_to_str(10, 17, buf, sizeof buf), (uintmax_t)(-1), __LINE__);
    check_str(buf, "keep", __LINE__);
}

int main(void) {
    run("decimal", test_decimal);
    run("other bases", test_other_bases);
    run("exact fit and too small", test_exact_fit_and_too_small);
    run("invalid base", test_invalid_base);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Work with the magnitude as a uint32_t: 0u - (uint32_t)v for negative v is defined, and gives
 *    2147483648 for INT32_MIN.
 *
 * 2. Fill a local char tmp[33] from the end (v % base gives the last digit). That's 32 binary
 *    digits plus a sign. Then you know the length before touching buf.
 *
 * 3. Required size is len + 1. If size < len + 1, return -1. Otherwise memcpy the digits and add
 *    the terminator.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why do the digits come out in reverse, and what are two ways to deal with that?
 *   - How would you avoid the division on a Cortex-M0, which has no hardware divider?
 *   - What changes for uint64_t on a 32-bit MCU?
 */
