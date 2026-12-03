/*
 * Exercise 01 - warm-up (5 min) - Quiz: what does this const lock?
 *
 * For each declaration (assume uint32_t x, y; exist and initialised pointers point at x),
 * decide which of the two writes compiles:
 *
 * - p = &y; (change where the pointer points)
 * - *p = 5; (change the data through the pointer)
 *
 *   #  Declaration
 *   1  uint32_t *p;
 *   2  const uint32_t *p;
 *   3  uint32_t const *p;
 *   4  uint32_t *const p = &x;
 *   5  const uint32_t *const p = &x;
 *   6  volatile uint32_t *p;
 *   7  const volatile uint32_t *p;
 *   8  uint32_t *volatile p;
 *
 * The answers are checked by hash, so this file doesn't give them away.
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
    "?", /*  1: uint32_t *p; */
    "?", /*  2: const uint32_t *p; */
    "?", /*  3: uint32_t const *p; */
    "?", /*  4: uint32_t *const p = &x; */
    "?", /*  5: const uint32_t *const p = &x; */
    "?", /*  6: volatile uint32_t *p; */
    "?", /*  7: const volatile uint32_t *p; */
    "?", /*  8: uint32_t *volatile p; */
};

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Read right to left from the name: "p is a const pointer to uint32_t" vs "p is a pointer to
 *    const uint32_t".
 *
 * 2. const applies to what is on its left. If nothing is on its left, it applies to what is on its
 *    right. So const uint32_t and uint32_t const are the same.
 *
 * 3. volatile never makes anything read-only. It only changes how accesses are compiled.
 */
