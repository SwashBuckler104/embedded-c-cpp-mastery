/*
 * Exercise 04 - core (10-15 min) - Find the bug: the frame that is always two bytes long
 *
 * A radio link sends frames of [4-byte header][payload][optional 2-byte CRC]. Bit 7 of the
 * header's flags byte says whether the CRC is present. The transmit path sizes its DMA transfer
 * with frame_length():
 *
 *     #define FRAME_HEADER  4u
 *     #define FLAG_HAS_CRC  0x80u
 *     size_t frame_length(size_t payload_len, uint8_t flags);
 *
 * Every frame on the air is 0 or 2 bytes long. The code in exercise.c compiles with no warnings
 * on GCC or Clang under -Wall -Wextra. Find the bug and fix it.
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

#define FRAME_HEADER 4u
#define FLAG_HAS_CRC 0x80u

/* ===================== YOUR CODE ===================== */

size_t frame_length(size_t payload_len, uint8_t flags) {
    return FRAME_HEADER + payload_len + (flags & FLAG_HAS_CRC) ? 2u : 0u;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_without_crc(void) {
    check_eq((uintmax_t)frame_length(0, 0x00), 4, __LINE__);
    check_eq((uintmax_t)frame_length(10, 0x00), 14, __LINE__);
    check_eq((uintmax_t)frame_length(10, 0x7F), 14, __LINE__); /* other flag bits don't matter */
}

static void test_with_crc(void) {
    check_eq((uintmax_t)frame_length(0, FLAG_HAS_CRC), 6, __LINE__);
    check_eq((uintmax_t)frame_length(10, FLAG_HAS_CRC), 16, __LINE__);
    check_eq((uintmax_t)frame_length(250, 0xFF), 256, __LINE__);
}

int main(void) {
    run("without crc", test_without_crc);
    run("with crc", test_with_crc);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Where does the condition of the ?: start?
 *
 * 2. ?: has lower precedence than +, so the whole sum FRAME_HEADER + payload_len + (flags &
 *    FLAG_HAS_CRC) is the condition, and the result is 2u or 0u.
 *
 * 3. Parenthesise the conditional, or better, compute the CRC length in its own named variable.
 *    Clang warns about this pattern when the condition is a bool, but not when it's a mask
 *    expression.
 */
