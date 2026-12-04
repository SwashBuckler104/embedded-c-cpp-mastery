/*
 * Exercise 02 - warm-up (10 min) - Quiz: defined or undefined?
 *
 * For each access, answer defined or undefined under the C17 effective-type rules (assume
 * correct alignment everywhere).
 *
 *   #   Access
 *   1   Reading an int object through an unsigned int *
 *   2   Reading a float object through a uint32_t *
 *   3   Reading any object's bytes through an unsigned char *
 *   4   Writing a uint32_t object byte by byte through a char *
 *   5   Reading a uint8_t buf[8] array (declared as such) through a uint32_t *
 *   6   Reading a const int object through an int * (no write)
 *   7   Reading the first member of struct pt { int x, y; } p; through (int *)&p
 *   8   In C: storing union member float f, then reading member uint32_t u
 *   9   memcpy(&u32, &f, 4) with float f
 *   10  Reading a uint32_t object through an int64_t *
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
    "?", /*  1: Reading an int object through an unsigned int * */
    "?", /*  2: Reading a float object through a uint32_t * */
    "?", /*  3: Reading any object's bytes through an unsigned char * */
    "?", /*  4: Writing a uint32_t object byte by byte through a char * */
    "?", /*  5: Reading a uint8_t buf[8] array (declared as such) through a uint32_t * */
    "?", /*  6: Reading a const int object through an int * (no write) */
    "?", /*  7: Reading the first member of struct pt { int x, y; } p; through (int *)&p */
    "?", /*  8: In C: storing union member float f, then reading member uint32_t u */
    "?", /*  9: memcpy(&u32, &f, 4) with float f */
    "?", /* 10: Reading a uint32_t object through an int64_t * */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0F1EB402u,
    0x9B61AD43u,
    0x0F1EB402u,
    0x0F1EB402u,
    0x9B61AD43u,
    0x0F1EB402u,
    0x0F1EB402u,
    0x0F1EB402u,
    0x0F1EB402u,
    0x9B61AD43u,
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

static void test_aliasing_quiz(void) { check_answers(); }

int main(void) {
    test_aliasing_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Character types are a one-way door: a char * may look at anything, but an object declared as
 *    a char array may not be read as anything else.
 *
 * 2. Signed/unsigned variants and qualified versions of the object's type are allowed.
 *
 * 3. The answer to 8 differs between C and C++.
 */
