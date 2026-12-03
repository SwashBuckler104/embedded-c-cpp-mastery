/*
 * Solution 02 - Quiz: on by default, `-Wall`, `-Wextra`, or neither?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "neither", /*  1: -Wshadow */
    "neither", /*  2: -Wconversion */
    "wextra",  /*  3: -Wsign-compare */
    "wall",    /*  4: -Wformat */
    "wextra",  /*  5: -Wimplicit-fallthrough */
    "wall",    /*  6: -Wparentheses */
    "wall",    /*  7: -Wswitch */
    "neither", /*  8: -Wdouble-promotion */
    "wextra",  /*  9: -Wmissing-field-initializers */
    "wextra",  /* 10: -Wtype-limits */
    "wall",    /* 11: -Wmisleading-indentation */
    "neither", /* 12: -Wcast-qual */
    "default", /* 13: -Wsizeof-array-argument */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
