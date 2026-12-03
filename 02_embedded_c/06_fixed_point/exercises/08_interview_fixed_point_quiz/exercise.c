/*
 * Exercise 08 - interview (10 min) - Quiz: fixed point
 *
 * True or false?
 *
 *   #   Statement
 *   1   A Q15 value can represent exactly +1.0.
 *   2   Adding two Q16.16 numbers needs no shift.
 *   3   Multiplying two Q15 numbers gives a result with 30 fraction bits.
 *   4   Fixed point has the same absolute resolution across its whole range; floating point
 *       doesn't.
 *   5   Truncating (shifting right without rounding) introduces a bias of about half an LSB
 *       toward minus infinity.
 *   6   Wrapping on overflow is usually acceptable for audio and control signals.
 *   7   A multiply-accumulate loop over many products needs guard bits (a wider accumulator) to
 *       avoid overflow.
 *   8   Right-shifting a negative signed integer is guaranteed by the C standard to be an
 *       arithmetic shift.
 *   9   A Cortex-M4 has DSP instructions for saturating arithmetic (such as QADD and SSAT).
 *   10  Q8.8 can represent 200.0.
 *   11  Using a binary angle (65536 = one turn) makes angle wraparound free with unsigned
 *       arithmetic.
 *   12  Converting an out-of-range float to an integer type is undefined behaviour in C.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: A Q15 value can represent exactly +1.0. */
    "?", /*  2: Adding two Q16.16 numbers needs no shift. */
    "?", /*  3: Multiplying two Q15 numbers gives a result with 30 fraction bits. */
    "?", /*  4: Fixed point has the same absolute resolution across its whole range; floating
            point doesn't. */
    "?", /*  5: Truncating (shifting right without rounding) introduces a bias of about half
            an LSB toward minus infinity. */
    "?", /*  6: Wrapping on overflow is usually acceptable for audio and control signals. */
    "?", /*  7: A multiply-accumulate loop over many products needs guard bits (a wider
            accumulator) to avoid overflow. */
    "?", /*  8: Right-shifting a negative signed integer is guaranteed by the C standard to
            be an arithmetic shift. */
    "?", /*  9: A Cortex-M4 has DSP instructions for saturating arithmetic (such as QADD and
            SSAT). */
    "?", /* 10: Q8.8 can represent 200.0. */
    "?", /* 11: Using a binary angle (65536 = one turn) makes angle wraparound free with
            unsigned arithmetic. */
    "?", /* 12: Converting an out-of-range float to an integer type is undefined behaviour in
            C. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_fixed_point_quiz(void) { check_answers(); }

int main(void) {
    test_fixed_point_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Q15's range is [-1, 1 - 2^-15]. Q8.8 as int16_t covers [-128, 128).
 *
 * 2. C leaves the right shift of a negative value implementation-defined (even C23). GCC and Clang
 *    document it as arithmetic.
 *
 * 3. Signals saturate: a motor command that wraps from +max to -max is a crash, not a rounding
 *    error.
 */
