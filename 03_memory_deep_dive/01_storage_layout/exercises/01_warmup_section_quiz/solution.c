/*
 * Solution 01 - Quiz: which section?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "rodata", /* item 1 */
    "data",   /* item 2 */
    "bss",    /* item 3 */
    "bss",    /* item 4 */
    "text",   /* item 5 */
    "data",   /* item 6 */
    "rodata", /* item 7 */
    "stack",  /* item 8 */
    "bss",    /* item 9 */
    "heap",   /* item 10 */
    "none",   /* item 11 */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xAC27DB8Eu,
    0xD872E2A5u,
    0x5FE47883u,
    0x5FE47883u,
    0xBDE64E3Eu,
    0xD872E2A5u,
    0xAC27DB8Eu,
    0x625163FFu,
    0x5FE47883u,
    0x266938DFu,
    0xADA7AFDBu,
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

static void test_section_quiz(void) { check_answers(); }

int main(void) {
    test_section_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
