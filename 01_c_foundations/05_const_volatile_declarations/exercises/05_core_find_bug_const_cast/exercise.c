/*
 * Exercise 05 - core (10 min) - Find the bug: casting away const
 *
 * to_upper_copy should copy src into dst, upper-casing ASCII letters, and must leave src
 * untouched. With a string literal argument it crashes with SIGSEGV. With a caller's buffer it
 * corrupts the caller's data. Fix exercise.c.
 *
 * WHY IT CRASHES
 *   String literals live in .rodata. On Linux that's a read-only page, and on an MCU it's flash.
 *   The const in the signature was a promise, and the cast (char *)src broke it. Writing to an
 *   object that was defined const is undefined behaviour. Here the MMU turns it into a crash. On
 *   a Cortex-M without an MPU, writing to flash typically faults on the bus or is silently
 *   ignored.
 *
 *     // Copy src into dst (dst_size includes room for the NUL), upper-casing a-z.
 *     // Truncates if needed; dst is always NUL-terminated when dst_size > 0.
 *     // Returns the number of characters written (excluding the NUL).
 *     size_t to_upper_copy(const char *src, char *dst, size_t dst_size);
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

size_t to_upper_copy(const char *src, char *dst, size_t dst_size) {
    /* Upper-case in place first, then copy. */
    char *s = (char *)src;
    for (char *p = s; *p != '\0'; p++) {
        if (*p >= 'a' && *p <= 'z') {
            *p = (char)(*p - 'a' + 'A');
        }
    }
    if (dst_size == 0) {
        return 0;
    }
    size_t n = 0;
    while (s[n] != '\0' && n + 1 < dst_size) {
        dst[n] = s[n];
        n++;
    }
    dst[n] = '\0';
    return n;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Any time you see (char *) applied to a const char *, ask why the cast was needed.
 *
 * 2. Transform each character as you copy it. You never need to modify src.
 *
 * 3. toupper takes an int that must be representable as unsigned char (or EOF). Cast (unsigned
 *    char)c first, or just test c >= 'a' && c <= 'z'.
 */
