/*
 * Exercise 08 - interview (10-15 min) - Find the bug: `strncpy` is not a safe `strcpy`
 *
 * A device registry stores a fixed-size name. Code review accepted strncpy as "the safe
 * version". Long names now make device_name_len read past the end of the allocation (ASan:
 * heap-buffer-overflow ... READ). Fix exercise.c.
 *
 *     #define NAME_CAP 8   // including the terminating NUL
 *     typedef struct { uint32_t id; char name[NAME_CAP]; } device_t;
 *
 *     // Store name, truncated to NAME_CAP - 1 characters; always NUL-terminated.
 *     // Returns true if it fit without truncation.
 *     bool device_set_name(device_t *d, const char *name);
 *     size_t device_name_len(const device_t *d);
 *
 * THE COMPILER SAW IT COMING
 *   GCC 8+ warns about this call at -O2: 'strncpy' specified bound 8 equals destination size
 *   [-Wstringop-truncation]. The stub silences that warning with a pragma, as legacy code often
 *   does. That pragma is part of the bug. Remove it once the code is fixed.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_CAP 8
typedef struct {
    uint32_t id;
    char name[NAME_CAP];
} device_t;
bool device_set_name(device_t *d, const char *name);

/* ===================== YOUR CODE ===================== */

/* GCC 8+ flags this exact call at -O2 (-Wstringop-truncation, part of -Wall).
 * Legacy code often silences the warning instead of fixing the call, as here. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wstringop-truncation"
#endif

bool device_set_name(device_t *d, const char *name) {
    strncpy(d->name, name, sizeof d->name); /* "safe" */
    return strlen(name) < sizeof d->name;
}

size_t device_name_len(const device_t *d) { return strlen(d->name); }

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

static void test_short_name(void) {
    device_t *d = malloc(sizeof *d);
    if (!check(d != NULL, __LINE__)) return;
    check(device_set_name(d, "imu0"), __LINE__);
    check_str(d->name, "imu0", __LINE__);
    check_eq((uintmax_t)device_name_len(d), 4, __LINE__);
    free(d);
}

static void test_long_name_is_truncated_and_terminated(void) {
    device_t *d = malloc(sizeof *d); /* name is the last member: ASan sees reads past it */
    if (!check(d != NULL, __LINE__)) return;
    check(!device_set_name(d, "barometer_left"), __LINE__);
    check_eq((uintmax_t)device_name_len(d), (uintmax_t)(NAME_CAP - 1), __LINE__);
    check_str(d->name, "baromet", __LINE__);
    free(d);
}

static void test_exact_fit_boundary(void) {
    device_t *d = malloc(sizeof *d);
    if (!check(d != NULL, __LINE__)) return;
    check(device_set_name(d, "1234567"), __LINE__);  /* 7 chars + NUL fits */
    check(!device_set_name(d, "12345678"), __LINE__); /* 8 chars does not */
    check_eq((uintmax_t)device_name_len(d), 7, __LINE__);
    free(d);
}

int main(void) {
    run("short name", test_short_name);
    run("long name is truncated and terminated", test_long_name_is_truncated_and_terminated);
    run("exact fit boundary", test_exact_fit_boundary);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What does strncpy(dst, src, n) write when strlen(src) >= n?
 *
 * 2. No terminator. So strlen(d->name) keeps reading past name[7], and since name is the last
 *    member of a heap object, past the allocation.
 *
 * 3. Copy at most NAME_CAP - 1 characters and write name[NAME_CAP - 1] = '\0', or use
 *    snprintf(d->name, sizeof d->name, "%s", name), whose return value also tells you about
 *    truncation.
 *
 * FOLLOW-UP QUESTIONS
 *   - What else does strncpy do that you rarely want? (It zero-pads the whole remaining buffer:
 *     writing 1 KB for a 2-character name.)
 *   - What was strncpy designed for? (Fixed-width, not-necessarily-terminated fields such as old
 *     Unix directory entries.)
 */
