/*
 * Exercise 06 - interview (10 min) - Quiz: defined, implementation-defined, unspecified or
 * undefined?
 *
 * For each item, choose defined, implementation-defined, unspecified or undefined under C17,
 * assuming 32-bit int.
 *
 *   #   Code or question
 *   1   int x = INT_MAX; x = x + 1;
 *   2   unsigned u = UINT_MAX; u = u + 1;
 *   3   The value of -7 >> 1
 *   4   In f(a(), b());, whether a() is called before b()
 *   5   int a[4]; int *p = a + 5; (p is never dereferenced)
 *   6   The value of sizeof(long)
 *   7   i = i++ + 1;
 *   8   The value of (int8_t)200
 *   9   memcpy(buf, buf + 1, 10);
 *   10  Whether plain char is signed
 *   11  int s = 1 << 31;
 *   12  Whether two identical string literals "abc" share the same storage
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
    "?", /*  1: int x = INT_MAX; x = x + 1; */
    "?", /*  2: unsigned u = UINT_MAX; u = u + 1; */
    "?", /*  3: The value of -7 >> 1 */
    "?", /*  4: In f(a(), b());, whether a() is called before b() */
    "?", /*  5: int a[4]; int *p = a + 5; (p is never dereferenced) */
    "?", /*  6: The value of sizeof(long) */
    "?", /*  7: i = i++ + 1; */
    "?", /*  8: The value of (int8_t)200 */
    "?", /*  9: memcpy(buf, buf + 1, 10); */
    "?", /* 10: Whether plain char is signed */
    "?", /* 11: int s = 1 << 31; */
    "?", /* 12: Whether two identical string literals "abc" share the same storage */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x9B61AD43u,
    0x0F1EB402u,
    0x667328AFu,
    0x02DD45CCu,
    0x9B61AD43u,
    0x667328AFu,
    0x9B61AD43u,
    0x667328AFu,
    0x9B61AD43u,
    0x667328AFu,
    0x9B61AD43u,
    0x02DD45CCu,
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

static void test_ub_classification_quiz(void) { check_answers(); }

int main(void) {
    test_ub_classification_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. - defined: the standard says exactly what happens.
 *    - implementation-defined: the implementation chooses, and must document the choice.
 *    - unspecified: one of several allowed outcomes, with no documentation required. It may even
 *      vary between runs.
 *    - undefined: no requirements at all. The optimiser may assume it never happens.
 *
 * 2. Conversions of an out-of-range value to a signed type are not UB. Arithmetic overflow in a
 *    signed type is.
 *
 * 3. Right-shifting a negative value was implementation-defined in C17 (and still is in C23). In
 *    C++20 it's defined as an arithmetic shift.
 */
