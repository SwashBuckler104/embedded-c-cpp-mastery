/*
 * Solution 01 - Quiz: which warning flag catches it?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "j", /*  1: float f(float x) { return x * 2.0; } */
    "h", /*  2: int f(int x) { if (x = 0) return 1; return 2; } */
    "b", /*  3: uint8_t f(int x) { return x; } */
    "a", /*  4: int count; int f(void) { int count = 0; return count; } */
    "k", /*  5: int f(void) { int a[4] = {0}; return a[4]; } (at -O2) */
    "l", /*  6: void f(const char *s) { char p = (char )s; p[0] = 0; } */
    "c", /*  7: int f(int a, unsigned b) { return a < b; } */
    "i", /*  8: typedef enum { A, B, C } e_t; int f(e_t e) { switch (e) { case A: return 1;
            case B: return 2; } return 0; } */
    "f", /*  9: int f(void) { int x; return x; } */
    "d", /* 10: void f(void) { printf("%d\n", 3.0); } */
    "e", /* 11: int f(int m) { int r = 0; switch (m) { case 0: r = 1; case 1: r += 2; break;
            } return r; } */
    "g", /* 12: int f(int a, int b) { return a; } */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xEF0C3A7Du,
    0xED0C3757u,
    0xE70C2DE5u,
    0xE40C292Cu,
    0xEE0C38EAu,
    0xE90C310Bu,
    0xE60C2C52u,
    0xEC0C35C4u,
    0xE30C2799u,
    0xE10C2473u,
    0xE00C22E0u,
    0xE20C2606u,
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

static void test_flag_for_snippet_quiz(void) { check_answers(); }

int main(void) {
    test_flag_for_snippet_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
