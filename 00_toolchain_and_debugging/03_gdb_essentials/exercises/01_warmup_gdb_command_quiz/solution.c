/*
 * Solution 01 - Quiz: which GDB command does it?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "e", /*  1: stop every time motor_update is called */
    "f", /*  2: stop when the global g_mode changes value */
    "a", /*  3: show the chain of calls that led to the current line */
    "d", /*  4: run until the current function returns, and print its return value */
    "b", /*  5: execute the next source line, stepping over calls */
    "c", /*  6: execute the next source line, stepping into calls */
    "g", /*  7: print 16 bytes at address buf in hex */
    "h", /*  8: print status in hexadecimal */
    "i", /*  9: stop at line 120 only when i == 37 */
    "j", /* 10: move to the caller's stack frame to inspect its locals */
    "k", /* 11: print speed automatically every time execution stops */
    "l", /* 12: show the CPU registers */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xE00C22E0u,
    0xE30C2799u,
    0xE40C292Cu,
    0xE10C2473u,
    0xE70C2DE5u,
    0xE60C2C52u,
    0xE20C2606u,
    0xED0C3757u,
    0xEC0C35C4u,
    0xEF0C3A7Du,
    0xEE0C38EAu,
    0xE90C310Bu,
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

static void test_gdb_command_quiz(void) { check_answers(); }

int main(void) {
    test_gdb_command_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
