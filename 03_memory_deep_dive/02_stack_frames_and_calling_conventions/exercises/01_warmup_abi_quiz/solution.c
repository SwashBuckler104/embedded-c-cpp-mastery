/*
 * Solution 01 - Quiz: calling conventions in numbers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "r0-r3",  /*  1: AAPCS (32-bit Arm): which registers carry the first four integer or
                 pointer arguments? */
    "r0",     /*  2: AAPCS: which register carries a 32-bit return value? */
    "lr",     /*  3: AAPCS: which register holds the return address right after a BL
                 instruction? */
    "r4-r11", /*  4: AAPCS: which core registers must a function preserve for its caller
                 (callee-saved)? */
    "8",      /*  5: AAPCS: to how many bytes must the stack be aligned at a public function
                 call? */
    "rdi",    /*  6: System V x86-64: which register carries the first integer or pointer
                 argument? */
    "16",     /*  7: System V x86-64: to how many bytes must the stack be aligned at a call
                 instruction? */
    "128",    /*  8: System V x86-64: how many bytes below the stack pointer (the red zone)
                 may a leaf function use without moving it? */
    "8",      /*  9: Cortex-M: how many words does the hardware push on exception entry with
                 no floating-point context? */
    "26",     /* 10: Cortex-M4F: how many words does that frame have when it includes
                 floating-point context? */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xAFA5534Du,
    0x0D53FF3Fu,
    0x5731E17Bu,
    0x2168BC4Eu,
    0x3D0CB547u,
    0x29F69B3Eu,
    0x19EB271Eu,
    0x6B385816u,
    0x3D0CB547u,
    0x8BF29659u,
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

static void test_abi_quiz(void) { check_answers(); }

int main(void) {
    test_abi_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
