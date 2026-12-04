/*
 * Exercise 05 - core (20 min) - `strlen`, `strcpy`, `strlcpy`
 *
 *     size_t my_strlen(const char *s);
 *     char  *my_strcpy(char *restrict dst, const char *restrict src);       // returns dst
 *     // Copy at most size-1 chars and always NUL-terminate (if size > 0).
 *     // Returns strlen(src), so truncation happened iff the result >= size.
 *     size_t my_strlcpy(char *restrict dst, const char *restrict src, size_t size);
 *
 * RULES
 *   - No library calls.
 *   - my_strlcpy must never write beyond dst[size - 1] and must read src only up to its NUL.
 *   - size == 0 writes nothing.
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
#include <stdlib.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

size_t my_strlen(const char *s) {
    (void)s;
    return 0; /* TODO */
}

char *my_strcpy(char *restrict dst, const char *restrict src) {
    (void)src;
    return dst; /* TODO */
}

size_t my_strlcpy(char *restrict dst, const char *restrict src, size_t size) {
    (void)dst;
    (void)src;
    (void)size;
    return 0; /* TODO */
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_strlen_values(void) {
    check_eq((uintmax_t)my_strlen(""), 0, __LINE__);
    check_eq((uintmax_t)my_strlen("a"), 1, __LINE__);
    check_eq((uintmax_t)my_strlen("$GPRMC,123519"), 13, __LINE__);
}

static void test_strcpy_copies_terminator(void) {
    char dst[16];
    memset(dst, 'x', sizeof dst);
    check_ptr(my_strcpy(dst, "abc"), dst, __LINE__);
    check_str(dst, "abc", __LINE__);
    check_eq((uintmax_t)dst[4], 'x', __LINE__);
}

static void test_strlcpy_fits_and_truncates(void) {
    char dst[8];
    memset(dst, 'x', sizeof dst);
    check_eq((uintmax_t)my_strlcpy(dst, "imu", sizeof dst), 3, __LINE__);
    check_str(dst, "imu", __LINE__);
    /* >= 8: truncated */
    check_eq((uintmax_t)my_strlcpy(dst, "barometer", sizeof dst), 9, __LINE__);
    check_str(dst, "baromet", __LINE__);
    check_eq((uintmax_t)my_strlcpy(dst, "1234567", sizeof dst), 7, __LINE__); /* exactly fits */
    check_str(dst, "1234567", __LINE__);
}

static void test_strlcpy_exact_heap_destination(void) {
    char *dst = malloc(4); /* ASan: writing dst[4] would be caught */
    if (!check(dst != NULL, __LINE__)) return;
    check_eq((uintmax_t)my_strlcpy(dst, "abcdef", 4), 6, __LINE__);
    check_str(dst, "abc", __LINE__);
    free(dst);
    char keep[2] = {'k', 'k'};
    check_eq((uintmax_t)my_strlcpy(keep, "zz", 0), 2, __LINE__);
    check_eq((uintmax_t)keep[0], 'k', __LINE__);
}

int main(void) {
    run("strlen values", test_strlen_values);
    run("strcpy copies terminator", test_strcpy_copies_terminator);
    run("strlcpy fits and truncates", test_strlcpy_fits_and_truncates);
    run("strlcpy exact heap destination", test_strlcpy_exact_heap_destination);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. strlen: walk a pointer to the NUL and return p - s.
 *
 * 2. strcpy: while ((*d++ = *s++) != '\0') {} copies the terminator too.
 *
 * 3. strlcpy: copy while i + 1 < size && src[i], write the NUL, then keep counting src to return
 *    its full length. The caller compares that with size to detect truncation.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is strcpy banned in many coding standards, and why isn't strncpy the fix? (See exercise
 *     08.)
 *   - strlcpy vs snprintf(dst, size, "%s", src): which one is standard C? (snprintf. strlcpy is
 *     BSD, and joined POSIX in 2024.)
 *   - How does glibc's strlen check 8 bytes at a time for a zero byte? ((x - 0x01..01) & ~x &
 *     0x80..80.)
 */
