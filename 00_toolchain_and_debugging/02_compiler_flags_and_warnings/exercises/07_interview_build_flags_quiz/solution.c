/*
 * Solution 07 - Quiz: what does each build flag do?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "d", /*  1: -O0 */
    "i", /*  2: -Og */
    "n", /*  3: -O2 */
    "a", /*  4: -Os */
    "e", /*  5: -g */
    "c", /*  6: -ffunction-sections -fdata-sections -Wl,--gc-sections */
    "k", /*  7: -fno-common */
    "f", /*  8: -fstack-protector-strong */
    "l", /*  9: -D_FORTIFY_SOURCE=2 (with optimisation) */
    "g", /* 10: -flto */
    "m", /* 11: -fno-strict-aliasing */
    "b", /* 12: -fwrapv */
    "j", /* 13: -Werror */
    "h", /* 14: -fsanitize=address,undefined */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
