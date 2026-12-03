/*
 * Exercise 07 - interview (10 min) - Quiz: what does each build flag do?
 *
 * Interviewers like to ask "what flags do you build firmware with, and why?". Match each flag
 * with its effect.
 *
 *   #   Flag
 *   1   -O0
 *   2   -Og
 *   3   -O2
 *   4   -Os
 *   5   -g
 *   6   -ffunction-sections -fdata-sections -Wl,--gc-sections
 *   7   -fno-common
 *   8   -fstack-protector-strong
 *   9   -D_FORTIFY_SOURCE=2 (with optimisation)
 *   10  -flto
 *   11  -fno-strict-aliasing
 *   12  -fwrapv
 *   13  -Werror
 *   14  -fsanitize=address,undefined
 *
 * Effects:
 *
 * - a: optimise for size, a common default for flash-limited MCUs
 * - b: makes signed overflow wrap (defined as two's complement) instead of being UB
 * - c: puts each function and object in its own section, so the linker can discard unreferenced
 *   ones
 * - d: no optimisation: every variable lives in memory, best for stepping, slowest code
 * - e: emits debug information (symbols, line tables) without changing the generated code
 * - f: inserts canaries in functions with local arrays, to detect stack buffer overflows at
 *   return
 * - g: optimise across translation units at link time
 * - h: run-time checks for memory errors and undefined behaviour, roughly 2x slower and more
 *   RAM
 * - i: optimisations that keep debugging reasonable
 * - j: makes every warning a build failure
 * - k: tentative definitions (int x; in two files) become multiple-definition link errors
 * - l: replaces some libc calls with checked versions when the buffer size is known at compile
 *   time
 * - m: tells the compiler that pointers of different types may alias, disabling type-based
 *   alias analysis
 * - n: standard optimisation level for release builds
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
    "?", /*  1: -O0 */
    "?", /*  2: -Og */
    "?", /*  3: -O2 */
    "?", /*  4: -Os */
    "?", /*  5: -g */
    "?", /*  6: -ffunction-sections -fdata-sections -Wl,--gc-sections */
    "?", /*  7: -fno-common */
    "?", /*  8: -fstack-protector-strong */
    "?", /*  9: -D_FORTIFY_SOURCE=2 (with optimisation) */
    "?", /* 10: -flto */
    "?", /* 11: -fno-strict-aliasing */
    "?", /* 12: -fwrapv */
    "?", /* 13: -Werror */
    "?", /* 14: -fsanitize=address,undefined */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xE10C2473u,
    0xEC0C35C4u,
    0xEB0C3431u,
    0xE40C292Cu,
    0xE00C22E0u,
    0xE60C2C52u,
    0xEE0C38EAu,
    0xE30C2799u,
    0xE90C310Bu,
    0xE20C2606u,
    0xE80C2F78u,
    0xE70C2DE5u,
    0xEF0C3A7Du,
    0xED0C3757u,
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

static void test_build_flags_quiz(void) { check_answers(); }

int main(void) {
    test_build_flags_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. -g and the optimisation level are independent: you can (and should) keep -g in release
 *    builds, and strip or keep the symbols separately.
 *
 * 2. -fno-common has been GCC's default since version 10. Older code that defined int x; in a
 *    header suddenly fails to link.
 *
 * 3. -fno-strict-aliasing (the Linux kernel uses it) and -fwrapv turn specific kinds of UB into
 *    defined behaviour, at some cost in optimisation.
 */
