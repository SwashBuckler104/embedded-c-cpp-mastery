/*
 * Solution 05 - Find the bug: the length check that lets everything through
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define FRAME_HEADER 4u
#define MAX_PAYLOAD 256u

/* ===================== SOLUTION ===================== */

bool payload_length(uint16_t frame_len, size_t *out) {
    /* Bug was: frame_len promotes to int, so frame_len - 4 is negative for
     * short frames, passes the upper-bound check, and the cast to size_t turns
     * it into ~2^64. Check the lower bound first, then subtract. */
    if (frame_len < FRAME_HEADER) {
        return false;
    }
    size_t payload = (size_t)frame_len - FRAME_HEADER;
    if (payload > MAX_PAYLOAD) {
        return false;
    }
    *out = payload;
    return true;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_normal_frames(void) {
    size_t n = 999;
    check(payload_length(4, &n), __LINE__);
    check_eq((uintmax_t)n, 0, __LINE__); /* header only */
    check(payload_length(20, &n), __LINE__);
    check_eq((uintmax_t)n, 16, __LINE__);
    check(payload_length(4 + 256, &n), __LINE__);
    check_eq((uintmax_t)n, 256, __LINE__);
}

static void test_too_long_rejected(void) {
    size_t n = 999;
    check(!payload_length(4 + 257, &n), __LINE__);
    check(!payload_length(UINT16_MAX, &n), __LINE__);
    check_eq((uintmax_t)n, 999, __LINE__);
}

static void test_shorter_than_header_rejected(void) {
    size_t n = 999;
    check(!payload_length(0, &n), __LINE__);
    check(!payload_length(2, &n), __LINE__);
    check(!payload_length(3, &n), __LINE__);
    check_eq((uintmax_t)n, 999, __LINE__);
}

int main(void) {
    run("normal frames", test_normal_frames);
    run("too long rejected", test_too_long_rejected);
    run("shorter than header rejected", test_shorter_than_header_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
