/*
 * Solution 07 - Integer to string (itoa) without the library
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

int i32_to_str(int32_t v, unsigned base, char *buf, size_t size) {
    static const char digits[] = "0123456789abcdef";
    if (base < 2u || base > 16u) {
        return -1;
    }
    char tmp[33]; /* worst case: '-' + 32 binary digits; built from the end */
    char *p = tmp + sizeof tmp;
    uint32_t mag = v < 0 ? 0u - (uint32_t)v : (uint32_t)v; /* defined for INT32_MIN */
    do {
        *--p = digits[mag % base];
        mag /= base;
    } while (mag != 0u);
    if (v < 0) {
        *--p = '-';
    }
    size_t len = (size_t)(tmp + sizeof tmp - p);
    if (size < len + 1u) {
        return -1; /* doesn't fit: buf untouched */
    }
    memcpy(buf, p, len);
    buf[len] = '\0';
    return (int)len;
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
