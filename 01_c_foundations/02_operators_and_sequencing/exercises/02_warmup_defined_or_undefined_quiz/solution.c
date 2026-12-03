/*
 * Solution 02 - Quiz: defined, unspecified or undefined?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "defined",     /*  1: i = i + 1; */
    "undefined",   /*  2: i = i++ + 1; */
    "undefined",   /*  3: a[i] = i++; */
    "unspecified", /*  4: int x = f() + g(); (which prints first?) */
    "defined",     /*  5: i++ && i++; */
    "defined",     /*  6: int x = (i++, i++); */
    "undefined",   /*  7: printf("%d %d\n", i++, i); */
    "defined",     /*  8: *p++ = j++; */
    "undefined",   /*  9: i = (j = 3) + (j = 4); */
    "defined",     /* 10: i += 1, j += i; */
    "defined",     /* 11: int x = i++ ? i : 0; */
    "defined",     /* 12: a[i++] = a[j++]; */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
