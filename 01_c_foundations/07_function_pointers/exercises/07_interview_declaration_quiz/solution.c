/*
 * Solution 07 - Quiz: read function pointer declarations
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "e", /*  1: int (*fp)(int); */
    "c", /*  2: int *fp(int); */
    "b", /*  3: void (*handlers[4])(void); */
    "f", /*  4: void (*signal(int sig, void (*fn)(int)))(int); */
    "h", /*  5: int (*(*fp)(void))[3]; */
    "g", /*  6: typedef void isr_t(void); isr_t *const vectors[16]; */
    "a", /*  7: uint8_t (*buf_ptr)[64]; */
    "d", /*  8: const char *(*name_of)(int); */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xE00C22E0u,
    0xE60C2C52u,
    0xE70C2DE5u,
    0xE30C2799u,
    0xED0C3757u,
    0xE20C2606u,
    0xE40C292Cu,
    0xE10C2473u,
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

static void test_declaration_quiz(void) { check_answers(); }

int main(void) {
    test_declaration_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
