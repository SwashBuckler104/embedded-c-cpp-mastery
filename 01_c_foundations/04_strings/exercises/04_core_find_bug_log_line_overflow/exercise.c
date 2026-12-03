/*
 * Exercise 04 - core (15-20 min) - Find the bug: the status line that overflows its buffer
 *
 * A telemetry task formats a status line for each motor into a caller-supplied buffer:
 *
 *     typedef struct {
 *         const char *name;
 *         int32_t rpm;
 *         int32_t current_ma;
 *         uint8_t fault;
 *     } motor_status_t;
 *
 *     // Writes "name rpm=<rpm> I=<mA>mA fault=<n>" into buf (always NUL-terminated).
 *     // Returns true if the whole line fit, false if it was truncated.
 *     bool format_status(char *buf, size_t size, const motor_status_t *st);
 *
 * It uses the textbook pos += snprintf(buf + pos, size - pos, ...) pattern. It worked for
 * months, until someone configured a motor with a long name. Now the device reboots
 * intermittently, and ASan reports a heap-buffer-overflow WRITE inside vsnprintf. Find the bug
 * in exercise.c and fix it.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

typedef struct {
    const char *name;
    int32_t rpm;
    int32_t current_ma;
    uint8_t fault;
} motor_status_t;

/* ===================== YOUR CODE ===================== */

bool format_status(char *buf, size_t size, const motor_status_t *st) {
    size_t pos = 0;
    pos += (size_t)snprintf(buf + pos, size - pos, "%s", st->name);
    pos += (size_t)snprintf(buf + pos, size - pos, " rpm=%" PRId32, st->rpm);
    pos += (size_t)snprintf(buf + pos, size - pos, " I=%" PRId32 "mA", st->current_ma);
    pos += (size_t)snprintf(buf + pos, size - pos, " fault=%u", (unsigned)st->fault);
    return pos < size;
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

/* Under ASan the buffer is allocated at its exact size, so ASan reports any
 * write past the end. Without ASan a guard region follows the buffer and the
 * tests check it by hand, so the overflow is still caught in a debug build. */
#ifdef HAVE_ASAN
#define GUARD 0
#else
#define GUARD 64
#endif

static char *alloc_buf(size_t size) {
    char *p = malloc(size + GUARD);
    if (p == NULL) {
        abort();
    }
    memset(p, '#', size + GUARD);
    return p;
}

static bool guard_intact(const char *p, size_t size) {
#if GUARD == 0
    (void)p;
    (void)size;
    return true; /* ASan watches the bytes after the buffer instead */
#else
    for (size_t i = 0; i < GUARD; i++) {
        if (p[size + i] != '#') {
            return false;
        }
    }
    return true;
#endif
}

static void test_fits(void) {
    motor_status_t st = {"M1", 1500, -320, 0};
    char *buf = alloc_buf(64);
    check(format_status(buf, 64, &st), __LINE__);
    check_str(buf, "M1 rpm=1500 I=-320mA fault=0", __LINE__);
    check(guard_intact(buf, 64), __LINE__);
    free(buf);
}

static void test_exactly_fits(void) {
    motor_status_t st = {"M1", 1500, -320, 7};
    size_t need = strlen("M1 rpm=1500 I=-320mA fault=7") + 1;
    char *buf = alloc_buf(need);
    check(format_status(buf, need, &st), __LINE__);
    check_str(buf, "M1 rpm=1500 I=-320mA fault=7", __LINE__);
    check(guard_intact(buf, need), __LINE__);
    free(buf);
}

static void test_long_name_truncates_without_overflow(void) {
    motor_status_t st = {"front_left_propeller_motor", 12000, 15000, 3};
    char *buf = alloc_buf(16);
    check(!format_status(buf, 16, &st), __LINE__);
    check_str(buf, "front_left_prop", __LINE__); /* 15 chars + '\0' */
    check(guard_intact(buf, 16), __LINE__);
    free(buf);
}

static void test_truncated_in_the_middle(void) {
    motor_status_t st = {"M2", 12000, 15000, 3};
    char *buf = alloc_buf(12);
    check(!format_status(buf, 12, &st), __LINE__);
    check_str(buf, "M2 rpm=1200", __LINE__);
    check(guard_intact(buf, 12), __LINE__);
    free(buf);
}

int main(void) {
    run("fits", test_fits);
    run("exactly fits", test_exactly_fits);
    run("long name truncates without overflow", test_long_name_truncates_without_overflow);
    run("truncated in the middle", test_truncated_in_the_middle);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What does snprintf return when the output doesn't fit?
 *
 * 2. It returns the length the output would have had. After a truncation, pos is larger than size,
 *    so size - pos wraps around to an enormous size_t, and the next snprintf believes it has
 *    almost 2^64 bytes of room.
 *
 * 3. After each call, check n < 0 || (size_t)n >= size - pos. If so, the buffer is full (and
 *    already terminated by snprintf): stop and return false. Or format the whole line with a
 *    single snprintf call and compare its return value with size once.
 */
