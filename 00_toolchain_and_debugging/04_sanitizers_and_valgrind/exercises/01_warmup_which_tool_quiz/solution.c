/*
 * Solution 01 - Quiz: which tool catches it?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "asan",     /*  1: writing one element past the end of a malloc'd array */
    "ubsan",    /*  2: int x = INT_MAX; x++; */
    "tsan",     /*  3: two threads incrementing a shared counter without a lock */
    "msan",     /*  4: branching on a local variable that was never initialised (Clang build
                   available) */
    "lsan",     /*  5: forgetting to free on an error path */
    "ubsan",    /*  6: uint32_t v = 1u << 32; with a run-time shift count */
    "asan",     /*  7: reading a struct member after free(obj) */
    "valgrind", /*  8: the same bug as 4, but you only have a release binary built by someone
                   else, without any sanitizer */
    "none",     /*  9: i = i++ + 1; */
    "ubsan",    /* 10: dereferencing a uint32_t * that points to an odd address */
    "none",     /* 11: a missing volatile on a flag set by an ISR (single-core MCU code
                   tested on the host) */
    "asan",     /* 12: returning the address of a local variable and reading through it after
                   the call */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xFEC3995Eu,
    0xA721B39Cu,
    0xE5C2FC57u,
    0xF6075EDAu,
    0x4E0E221Fu,
    0xA721B39Cu,
    0xFEC3995Eu,
    0xC19D8D6Au,
    0xADA7AFDBu,
    0xA721B39Cu,
    0xADA7AFDBu,
    0xFEC3995Eu,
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

static void test_which_tool_quiz(void) { check_answers(); }

int main(void) {
    test_which_tool_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
