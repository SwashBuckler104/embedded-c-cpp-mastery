/*
 * Exercise 02 - warm-up (10 min) - Quiz: calling conventions on x86-64 and Cortex-M
 *
 * To read a listing, you need to know where arguments arrive and where results go. Answer for
 * the System V x86-64 ABI (Linux) and the AAPCS (32-bit Arm, Cortex-M), for integer and pointer
 * arguments. Use lower-case register names (rdi, r0, stack, ...).
 *
 *   #   Question
 *   1   SysV: first argument
 *   2   SysV: second argument
 *   3   SysV: return value
 *   4   SysV: seventh argument
 *   5   AAPCS: first argument
 *   6   AAPCS: fourth argument
 *   7   AAPCS: fifth argument
 *   8   AAPCS: return value (32-bit)
 *   9   AAPCS: holds the return address after a bl
 *   10  AAPCS: how many bytes the stack pointer must be aligned to at a public function call
 *   11  SysV: same question
 *   12  AAPCS: is r4 caller-saved or callee-saved? (answer caller or callee)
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
    "?", /*  1: SysV: first argument */
    "?", /*  2: SysV: second argument */
    "?", /*  3: SysV: return value */
    "?", /*  4: SysV: seventh argument */
    "?", /*  5: AAPCS: first argument */
    "?", /*  6: AAPCS: fourth argument */
    "?", /*  7: AAPCS: fifth argument */
    "?", /*  8: AAPCS: return value (32-bit) */
    "?", /*  9: AAPCS: holds the return address after a bl */
    "?", /* 10: AAPCS: how many bytes the stack pointer must be aligned to at a public
            function call */
    "?", /* 11: SysV: same question */
    "?", /* 12: AAPCS: is r4 caller-saved or callee-saved? (answer caller or callee) */
};

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. SysV passes six integer arguments in registers: rdi, rsi, rdx, rcx, r8, r9. AAPCS passes
 *    four: r0-r3.
 *
 * 2. Both conventions return a 32- or 64-bit integer in the first argument register's role: rax on
 *    x86-64, r0 on Arm.
 *
 * 3. AAPCS: r0-r3 and r12 may be clobbered by a callee (caller-saved), and r4-r11 must be
 *    preserved (callee-saved). Stack alignment at public interfaces is 8 bytes on AAPCS and 16
 *    bytes on SysV x86-64.
 */
