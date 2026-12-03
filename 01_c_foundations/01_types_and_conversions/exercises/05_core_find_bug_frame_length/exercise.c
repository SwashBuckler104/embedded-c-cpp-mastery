/*
 * Exercise 05 - core (15-20 min) - Find the bug: the length check that lets everything through
 *
 * A serial protocol sends frames of [4-byte header][payload], and the receiver gets the total
 * frame length as a uint16_t from the DMA controller. payload_length() must reject frames that
 * are shorter than the header or whose payload is longer than MAX_PAYLOAD, and otherwise report
 * the payload length.
 *
 * exercise.c compiles without a single warning under -Wall -Wextra -Wconversion
 * -Wsign-conversion and handles every normal frame correctly. A fuzzer then finds that a 2-byte
 * frame is accepted with a payload length of 18446744073709551614 bytes, which the caller
 * passes to memcpy. Find out why, and fix it.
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

#define FRAME_HEADER 4u
#define MAX_PAYLOAD 256u

/* ===================== YOUR CODE ===================== */

/* The header size as a signed constant, "so the subtraction can go negative
 * and the check below catches it". */
#define HEADER_BYTES 4

bool payload_length(uint16_t frame_len, size_t *out) {
    int payload = frame_len - HEADER_BYTES;
    if (payload > (int)MAX_PAYLOAD) {
        return false;
    }
    *out = (size_t)payload;
    return true;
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

/*
 * HINTS (read one at a time)
 *
 * 1. What is the type of frame_len - FRAME_HEADER? Then what is the type of frame_len -
 *    HEADER_BYTES when HEADER_BYTES is a plain int?
 *
 * 2. uint16_t promotes to int, so 2 - 4 is -2, a perfectly valid int. -2 > 256 is false, so the
 *    length check passes. The explicit cast to size_t then turns -2 into a huge number.
 *
 * 3. Check the lower bound separately and first (frame_len < FRAME_HEADER), then subtract. Doing
 *    the arithmetic in an unsigned type would also "work" here, but the lower-bound check states
 *    the intent.
 */
