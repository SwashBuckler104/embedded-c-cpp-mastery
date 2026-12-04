/*
 * Exercise 07 - interview (40 min) - A minimal `snprintf` for a small target
 *
 * Full printf pulls in tens of kilobytes (floating point, locales, malloc in some libraries),
 * so small firmware often has its own formatter for logs. Write one with snprintf semantics:
 *
 *     // Supports %d %i %u %x %X %c %s %% and an optional zero flag and width for the integer
 *     // conversions: %08x, %5d, %02u. Anything else after % is copied literally, % included.
 *     // Writes at most cap - 1 characters and always terminates the string if cap > 0. Returns the
 *     // length the full output would have had (so a result >= cap means it was truncated).
 *     int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap);
 *     int mini_snprintf(char *buf, size_t cap, const char *fmt, ...)
 *         __attribute__((format(printf, 3, 4)));
 *
 * Details the checks test:
 *
 * - %d handles INT_MIN (negating it in int overflows).
 * - %s with a NULL pointer prints (null).
 * - Width pads on the left with spaces, or with zeros after any minus sign: %05d of -42 is
 *   -0042.
 * - Characters that don't fit are still counted in the return value.
 *
 * The format attribute lets GCC and Clang check every call's arguments against the format
 * string, as they do for printf.
 *
 * Follow-ups: how would you add %f without pulling in the float library? Why must this never be
 * called from an interrupt handler on some systems, and what would make it safe?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap) {
    /* TODO: this copies the format string and ignores every conversion */
    (void)ap;
    size_t n = 0;
    for (; fmt[n] != '\0'; n++) {
        if (n + 1u < cap) {
            buf[n] = fmt[n];
        }
    }
    if (cap > 0u) {
        buf[n < cap ? n : cap - 1u] = '\0';
    }
    return (int)n;
}

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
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

/* Compare against the C library for everything both support. */
#define SAME(...)                                                    \
    do {                                                             \
        char mine[64], libc[64];                                     \
        const int a = mini_snprintf(mine, sizeof mine, __VA_ARGS__); \
        const int b = snprintf(libc, sizeof libc, __VA_ARGS__);      \
        check_eq((uintmax_t)a, (uintmax_t)b, __LINE__);              \
        check_str(mine, libc, __LINE__);                             \
    } while (0)

static void test_conversions_match_the_library(void) {
    SAME("plain text");
    SAME("%d %i %u", 42, -7, 4000000000u);
    SAME("%d|%d", INT_MIN, INT_MAX);
    SAME("%x %X %x", 0xBEEFu, 0xbeefu, 0u);
    SAME("%c%c%c", 'a', 'B', '9');
    SAME("[%s] [%s]", "motor", "");
    SAME("100%%");
    SAME("%08x|%5d|%02u|%05d|%3d", 0x1234u, 42, 7u, -42, -1234);
    SAME("%0d|%1d|%4x", 5, 0, 0xABCDEu);
    SAME("t=%u.%03u s", 12u, 5u);
}

static int call_v(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}

/* call_v has no format attribute, so these deliberately odd formats compile without -Wformat
 * errors; the attributed mini_snprintf would (rightly) reject them at compile time. */
static void test_null_string_and_unknown_sequences(void) {
    char buf[32];
    check_eq((uintmax_t)call_v(buf, sizeof buf, "[%s]", (const char *)NULL), 8, __LINE__);
    check_str(buf, "[(null)]", __LINE__);
    check_eq((uintmax_t)call_v(buf, sizeof buf, "a%qb%"), 5, __LINE__);
    check_str(buf, "a%qb%", __LINE__);
    check_eq((uintmax_t)call_v(buf, sizeof buf, "%5q"), 3, __LINE__);
    check_str(buf, "%5q", __LINE__);
}

static void test_truncation(void) {
    char buf[8];
    memset(buf, '#', sizeof buf);
    check_eq((uintmax_t)mini_snprintf(buf, sizeof buf, "speed=%d rpm", 12345), 15, __LINE__);
    check_str(buf, "speed=1", __LINE__);
    check_eq((uintmax_t)mini_snprintf(buf, 1, "abc"), 3, __LINE__);
    check_str(buf, "", __LINE__);
    buf[0] = 'Z';
    check_eq((uintmax_t)mini_snprintf(buf, 0, "abc%d", 1), 4, __LINE__);
    check_eq((uintmax_t)buf[0], 'Z', __LINE__); /* cap 0: nothing written at all */
}

int main(void) {
    run("conversions match the library", test_conversions_match_the_library);
    run("null string and unknown sequences", test_null_string_and_unknown_sequences);
    run("truncation", test_truncation);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. One helper, put(ctx, ch), that stores the character if there's room and always counts it,
 *    keeps the truncation logic in one place.
 *
 * 2. Format integers into a small local buffer backwards (digit by digit, % base), using an
 *    unsigned magnitude: for %d, 0u - (unsigned)v is the magnitude of a negative v, even INT_MIN.
 *
 * 3. mini_snprintf is va_start, a call to mini_vsnprintf, and va_end.
 */
