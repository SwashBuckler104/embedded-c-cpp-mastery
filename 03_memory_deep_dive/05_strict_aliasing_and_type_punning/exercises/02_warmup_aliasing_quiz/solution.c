/*
 * Solution 02 - Quiz: defined or undefined?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "defined",   /*  1: Reading an int object through an unsigned int * */
    "undefined", /*  2: Reading a float object through a uint32_t * */
    "defined",   /*  3: Reading any object's bytes through an unsigned char * */
    "defined",   /*  4: Writing a uint32_t object byte by byte through a char * */
    "undefined", /*  5: Reading a uint8_t buf[8] array (declared as such) through a uint32_t
                    * */
    "defined",   /*  6: Reading a const int object through an int * (no write) */
    "defined",   /*  7: Reading the first member of struct pt { int x, y; } p; through (int
                    *)&p */
    "defined",   /*  8: In C: storing union member float f, then reading member uint32_t u */
    "defined",   /*  9: memcpy(&u32, &f, 4) with float f */
    "undefined", /* 10: Reading a uint32_t object through an int64_t * */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
