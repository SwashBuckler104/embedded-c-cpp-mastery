/*
 * Solution 05 - `strlen`, `strcpy`, `strlcpy`
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

size_t my_strlen(const char *s) {
    const char *p = s;
    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - s);
}

char *my_strcpy(char *restrict dst, const char *restrict src) {
    char *d = dst;
    while ((*d++ = *src++) != '\0') {
    }
    return dst;
}

size_t my_strlcpy(char *restrict dst, const char *restrict src, size_t size) {
    size_t i = 0;
    if (size > 0u) {
        while (i + 1u < size && src[i] != '\0') {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
    }
    while (src[i] != '\0') { /* finish measuring src */
        i++;
    }
    return i;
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
