/*
 * Exercise 07 - interview (10 min) - Quiz: linkage and storage duration
 *
 * For each declaration in this C file, give its linkage (none, internal, external) and storage
 * duration (automatic or static). 9 none automatic.
 *
 *     // file scope
 *     int a;                        // 1
 *     static int b;                 // 2
 *     extern int c;                 // 3
 *     const int d = 1;              // 4  (this is C, not C++)
 *     static const int k = 2;       // 5
 *
 *     void f(void) {
 *         int e;                    // 6
 *         static int h;             // 7
 *         extern int a;             // 8
 *     }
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
    "?", /* 1 ? */
    "?", /* 2 ? */
    "?", /* 3 ? */
    "?", /* 4 ? */
    "?", /* 5 ? */
    "?", /* 6 ? */
    "?", /* 7 ? */
    "?", /* 8 ? */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x97EDC15Fu,
    0xFC956310u,
    0x44ECF375u,
    0x075A89C0u,
    0xBC4809E9u,
    0xE1F42BD2u,
    0x55AAF6DEu,
    0xA22D49CCu,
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

static void test_linkage_quiz(void) { check_answers(); }

int main(void) {
    test_linkage_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Every file-scope object has static storage duration. Block-scope objects are automatic unless
 *    declared static or extern.
 *
 * 2. static means two different things: at file scope it gives internal linkage, and at block
 *    scope it gives static storage with no linkage.
 *
 * 3. C and C++ differ for 4: in C++ a namespace-scope const variable has internal linkage by
 *    default. In C it has external linkage.
 *
 * FOLLOW-UP QUESTIONS
 *   - Which of these occupy space in .bss, .data, .rodata, or nowhere?
 *   - What does the linker do with int a; appearing in two .c files under GCC 9 vs GCC 10?
 */
