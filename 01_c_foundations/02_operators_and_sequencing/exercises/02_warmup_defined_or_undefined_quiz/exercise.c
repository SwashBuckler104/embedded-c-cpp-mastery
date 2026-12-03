/*
 * Exercise 02 - warm-up (10 min) - Quiz: defined, unspecified or undefined?
 *
 * For each statement (in C17, with int i = 1, j = 2, a[4] = {0}; int *p = a; and functions f(),
 * g() that print something), answer:
 *
 * - defined: one possible result, guaranteed.
 * - unspecified: the program is valid, but the standard allows more than one order or result.
 * - undefined: undefined behaviour; anything may happen.
 *
 *   #   Statement
 *   1   i = i + 1;
 *   2   i = i++ + 1;
 *   3   a[i] = i++;
 *   4   int x = f() + g(); (which prints first?)
 *   5   i++ && i++;
 *   6   int x = (i++, i++);
 *   7   printf("%d %d\n", i++, i);
 *   8   *p++ = j++;
 *   9   i = (j = 3) + (j = 4);
 *   10  i += 1, j += i;
 *   11  int x = i++ ? i : 0;
 *   12  a[i++] = a[j++];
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
    "?", /*  1: i = i + 1; */
    "?", /*  2: i = i++ + 1; */
    "?", /*  3: a[i] = i++; */
    "?", /*  4: int x = f() + g(); (which prints first?) */
    "?", /*  5: i++ && i++; */
    "?", /*  6: int x = (i++, i++); */
    "?", /*  7: printf("%d %d\n", i++, i); */
    "?", /*  8: *p++ = j++; */
    "?", /*  9: i = (j = 3) + (j = 4); */
    "?", /* 10: i += 1, j += i; */
    "?", /* 11: int x = i++ ? i : 0; */
    "?", /* 12: a[i++] = a[j++]; */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0F1EB402u,
    0x9B61AD43u,
    0x9B61AD43u,
    0x02DD45CCu,
    0x0F1EB402u,
    0x0F1EB402u,
    0x9B61AD43u,
    0x0F1EB402u,
    0x9B61AD43u,
    0x0F1EB402u,
    0x0F1EB402u,
    0x0F1EB402u,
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

static void test_defined_or_undefined_quiz(void) { check_answers(); }

int main(void) {
    test_defined_or_undefined_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The rule: between two sequence points (C11 says "unsequenced"), an object may be modified at
 *    most once, and if it's modified, it may only be read to compute its new value.
 *
 * 2. &&, ||, ?: (after the condition) and the comma operator sequence their left operand before
 *    their right. The commas separating function arguments don't.
 *
 * 3. Function calls are never interleaved, but the order in which f() and g() run is unspecified.
 *    That's not undefined: the program is valid.
 */
