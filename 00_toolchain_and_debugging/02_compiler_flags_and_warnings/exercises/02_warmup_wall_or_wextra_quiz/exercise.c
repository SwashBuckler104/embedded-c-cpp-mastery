/*
 * Exercise 02 - warm-up (5-10 min) - Quiz: on by default, `-Wall`, `-Wextra`, or neither?
 *
 * -Wall doesn't mean "all warnings", and some of the most useful ones need asking for by name.
 * For GCC 11, compiling C, say which group first turns each warning on:
 *
 * - default: on even without any -W flag
 * - wall: enabled by -Wall
 * - wextra: enabled by -Wextra (and not by -Wall)
 * - neither: only when you name it
 *
 *   #   Warning
 *   1   -Wshadow
 *   2   -Wconversion
 *   3   -Wsign-compare
 *   4   -Wformat
 *   5   -Wimplicit-fallthrough
 *   6   -Wparentheses
 *   7   -Wswitch
 *   8   -Wdouble-promotion
 *   9   -Wmissing-field-initializers
 *   10  -Wtype-limits
 *   11  -Wmisleading-indentation
 *   12  -Wcast-qual
 *   13  -Wsizeof-array-argument
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   You can check most of them yourself, for example:
 *     gcc -Q -Wall --help=warnings -x c | grep -- -Wswitch
 *   (and the same with -Wextra). For warnings that take a level, such as -Wformat=1, that
 *   listing is ambiguous: the GCC manual's "Warning Options" page is the authority.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: -Wshadow */
    "?", /*  2: -Wconversion */
    "?", /*  3: -Wsign-compare */
    "?", /*  4: -Wformat */
    "?", /*  5: -Wimplicit-fallthrough */
    "?", /*  6: -Wparentheses */
    "?", /*  7: -Wswitch */
    "?", /*  8: -Wdouble-promotion */
    "?", /*  9: -Wmissing-field-initializers */
    "?", /* 10: -Wtype-limits */
    "?", /* 11: -Wmisleading-indentation */
    "?", /* 12: -Wcast-qual */
    "?", /* 13: -Wsizeof-array-argument */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x992A04A8u,
    0x992A04A8u,
    0x9809C24Cu,
    0xA7262D15u,
    0x9809C24Cu,
    0xA7262D15u,
    0xA7262D15u,
    0x992A04A8u,
    0x9809C24Cu,
    0x9809C24Cu,
    0xA7262D15u,
    0x992A04A8u,
    0x933B5BDEu,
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

static void test_wall_or_wextra_quiz(void) { check_answers(); }

int main(void) {
    test_wall_or_wextra_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. -Wall collects warnings about constructs that are almost always mistakes and easy to avoid.
 *    -Wextra adds more that are sometimes noisy.
 *
 * 2. The two flags this repository adds by name, -Wshadow and -Wconversion, are in neither group.
 *    That's why the course's build lists them explicitly.
 *
 * 3. -Wsign-compare is in -Wall for C++ but only -Wextra for C. -Wsizeof-array-argument is on by
 *    default: it caught sizeof of an array parameter in the pointers lesson.
 */
