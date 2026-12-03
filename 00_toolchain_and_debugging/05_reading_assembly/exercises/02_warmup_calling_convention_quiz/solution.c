/*
 * Solution 02 - Quiz: calling conventions on x86-64 and Cortex-M
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "rdi",    /*  1: SysV: first argument */
    "rsi",    /*  2: SysV: second argument */
    "rax",    /*  3: SysV: return value */
    "stack",  /*  4: SysV: seventh argument */
    "r0",     /*  5: AAPCS: first argument */
    "r3",     /*  6: AAPCS: fourth argument */
    "stack",  /*  7: AAPCS: fifth argument */
    "r0",     /*  8: AAPCS: return value (32-bit) */
    "lr",     /*  9: AAPCS: holds the return address after a bl */
    "8",      /* 10: AAPCS: how many bytes the stack pointer must be aligned to at a public
                 function call */
    "16",     /* 11: SysV: same question */
    "callee", /* 12: AAPCS: is r4 caller-saved or callee-saved? (answer caller or callee) */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0x29F69B3Eu,
    0x49DC8A21u,
    0x3CFF07ECu,
    0x625163FFu,
    0x0D53FF3Fu,
    0x0E5400D2u,
    0x625163FFu,
    0x0D53FF3Fu,
    0x5731E17Bu,
    0x3D0CB547u,
    0x19EB271Eu,
    0x55F0DD53u,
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

static void test_calling_convention_quiz(void) { check_answers(); }

int main(void) {
    test_calling_convention_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
