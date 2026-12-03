/*
 * Solution 01 - Quiz: what does this const lock?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "both",    /*  1: uint32_t *p; */
    "pointer", /*  2: const uint32_t *p; */
    "pointer", /*  3: uint32_t const *p; */
    "pointee", /*  4: uint32_t *const p = &x; */
    "neither", /*  5: const uint32_t *const p = &x; */
    "both",    /*  6: volatile uint32_t *p; */
    "pointer", /*  7: const volatile uint32_t *p; */
    "both",    /*  8: uint32_t *volatile p; */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xEA81EEA2u,
    0xA35F792Au,
    0xA35F792Au,
    0xAE5F8A7Bu,
    0x992A04A8u,
    0xEA81EEA2u,
    0xA35F792Au,
    0xEA81EEA2u,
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

static void test_const_placement_quiz(void) { check_answers(); }

int main(void) {
    test_const_placement_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
