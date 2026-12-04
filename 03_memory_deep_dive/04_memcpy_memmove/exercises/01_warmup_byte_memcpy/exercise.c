/*
 * Exercise 01 - warm-up (5-10 min) - `memcpy`, one byte at a time
 *
 *     void *my_memcpy(void *restrict dst, const void *restrict src, size_t n);  // returns dst
 *
 * RULES
 *   - No library calls. Copy through unsigned char pointers.
 *   - n == 0 touches nothing (and dst/src may then be any valid or one-past-the-end pointer).
 *   - The ranges never overlap (that's the contract restrict states).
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

void *my_memcpy(void *restrict dst, const void *restrict src, size_t n) {
    (void)src;
    (void)n;
    return dst; /* TODO */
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

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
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

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_copies_and_returns_dst(void) {
    const char src[] = "flight controller";
    char dst[sizeof src] = {0};
    check_ptr(my_memcpy(dst, src, sizeof src), dst, __LINE__);
    check_str(dst, src, __LINE__);
}

static void test_zero_length_touches_nothing(void) {
    unsigned char dst[4] = {1, 2, 3, 4};
    const unsigned char src[4] = {9, 9, 9, 9};
    my_memcpy(dst, src, 0);
    check_eq((uintmax_t)dst[0], 1, __LINE__);
}

static void test_exact_range_with_guards(void) {
    for (size_t n = 0; n <= 70; n++) {
        unsigned char src[80];
        unsigned char dst[80];
        for (size_t i = 0; i < 80; i++) {
            src[i] = (unsigned char)(i * 7u + 1u);
            dst[i] = 0xEE;
        }
        my_memcpy(dst + 3, src + 5, n);
        check_mem(dst + 3, src + 5, n, __LINE__);
        check_eq((uintmax_t)dst[2], 0xEE, __LINE__);
        check_eq((uintmax_t)dst[3 + n], 0xEE, __LINE__);
    }
}

int main(void) {
    run("copies and returns dst", test_copies_and_returns_dst);
    run("zero length touches nothing", test_zero_length_touches_nothing);
    run("exact range with guards", test_exact_range_with_guards);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. void * has no element size, so you can't do arithmetic on it in standard C. Convert to
 *    unsigned char * first.
 *
 * 2. while (n--) *d++ = *s++;
 *
 * 3. Return the original dst, not the advanced pointer.
 */
