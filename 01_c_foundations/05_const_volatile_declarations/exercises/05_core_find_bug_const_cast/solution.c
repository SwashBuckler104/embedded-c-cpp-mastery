/*
 * Solution 05 - Find the bug: casting away const
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

size_t to_upper_copy(const char *src, char *dst, size_t dst_size) {
    if (dst_size == 0) {
        return 0;
    }
    size_t n = 0;
    while (src[n] != '\0' && n + 1 < dst_size) {
        const char c = src[n];
        dst[n] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
        n++;
    }
    dst[n] = '\0';
    return n;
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

static void test_caller_buffer_is_not_modified(void) {
    char src[] = "gps fix: 3d";
    char dst[32];
    check_eq((uintmax_t)to_upper_copy(src, dst, sizeof dst), 11, __LINE__);
    check_str(dst, "GPS FIX: 3D", __LINE__);
    check_str(src, "gps fix: 3d", __LINE__);
}

static void test_string_literal_source(void) {
    char dst[16];
    /* the literal "arm" lives in read-only memory (.rodata) */
    check_eq((uintmax_t)to_upper_copy("arm", dst, sizeof dst), 3, __LINE__);
    check_str(dst, "ARM", __LINE__);
}

static void test_truncation_and_zero_size(void) {
    char dst[4] = {'x', 'x', 'x', 'x'};
    check_eq((uintmax_t)to_upper_copy("abcdef", dst, sizeof dst), 3, __LINE__);
    check_str(dst, "ABC", __LINE__);
    check_eq((uintmax_t)to_upper_copy("abc", dst, 0), 0, __LINE__);
    check_str(dst, "ABC", __LINE__); /* untouched */
}

static void test_non_letters_pass_through(void) {
    char dst[16];
    to_upper_copy("a1_Z\xE9", dst, sizeof dst);
    check_str(dst, "A1_Z\xE9", __LINE__); /* bytes >= 0x80 unchanged */
}

int main(void) {
    run("caller buffer is not modified", test_caller_buffer_is_not_modified);
    run("string literal source", test_string_literal_source);
    run("truncation and zero size", test_truncation_and_zero_size);
    run("non letters pass through", test_non_letters_pass_through);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
