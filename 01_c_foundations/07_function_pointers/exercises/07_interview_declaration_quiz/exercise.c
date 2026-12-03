/*
 * Exercise 07 - interview (10 min) - Quiz: read function pointer declarations
 *
 * For each declaration, pick the matching description. The checks store hashes, so it won't
 * reveal the answers.
 *
 *   #  Declaration
 *   1  int (*fp)(int);
 *   2  int *fp(int);
 *   3  void (*handlers[4])(void);
 *   4  void (*signal(int sig, void (*fn)(int)))(int);
 *   5  int (*(*fp)(void))[3];
 *   6  typedef void isr_t(void); isr_t *const vectors[16];
 *   7  uint8_t (*buf_ptr)[64];
 *   8  const char *(*name_of)(int);
 *
 * Descriptions:
 *
 * - a: a pointer to an array of 64 uint8_t
 * - b: an array of 4 pointers to functions taking nothing and returning nothing
 * - c: a function taking int and returning a pointer to int
 * - d: a pointer to a function taking int and returning a pointer to const char
 * - e: a pointer to a function taking int and returning int
 * - f: a function taking an int and a pointer to a function (int) -> void, returning a pointer
 *   to a function (int) -> void
 * - g: an array of 16 constant pointers to functions taking nothing and returning nothing
 * - h: a pointer to a function taking nothing that returns a pointer to an array of 3 int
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
    "?", /*  1: int (*fp)(int); */
    "?", /*  2: int *fp(int); */
    "?", /*  3: void (*handlers[4])(void); */
    "?", /*  4: void (*signal(int sig, void (*fn)(int)))(int); */
    "?", /*  5: int (*(*fp)(void))[3]; */
    "?", /*  6: typedef void isr_t(void); isr_t *const vectors[16]; */
    "?", /*  7: uint8_t (*buf_ptr)[64]; */
    "?", /*  8: const char *(*name_of)(int); */
};

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. The "spiral" or "right-left" rule: start at the name, read right while you can (() is a
 *    function, [] is an array), then left (* is a pointer), and jump out of each pair of
 *    parentheses.
 *
 * 2. Without the parentheses around *fp, the () binds first: int *fp(int) declares a function, not
 *    a pointer.
 *
 * 3. Number 4 is the real prototype of the standard signal() function. With typedef void
 *    sighandler_t(int); it becomes sighandler_t *signal(int, sighandler_t *);.
 */
