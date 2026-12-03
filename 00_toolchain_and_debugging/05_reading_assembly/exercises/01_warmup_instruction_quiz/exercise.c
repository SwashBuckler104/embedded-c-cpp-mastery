/*
 * Exercise 01 - warm-up (10 min) - Quiz: what does each instruction do?
 *
 * Instructions you'll meet in almost every listing, x86-64 (AT&T syntax, as GCC prints it: op
 * source, destination) and Arm Thumb-2 (op destination, sources). Match each one to its
 * meaning.
 *
 *   #   Instruction
 *   1   movl 4(%rdi), %eax
 *   2   leaq (%rdi,%rsi,2), %rax
 *   3   movzbl %al, %eax
 *   4   cmpq %rsi, %rdi then jne .L7
 *   5   xorl %eax, %eax
 *   6   ldr r2, [r3, #4]!
 *   7   str r1, [r0]
 *   8   bl sensor_read
 *   9   bx lr
 *   10  push {r4, lr}
 *   11  cbz r1, .L6
 *   12  sxth r0, r0
 *
 * Meanings:
 *
 * - a: return from a function (branch to the return address in the link register)
 * - b: load the 32-bit value at address rdi + 4 into eax
 * - c: compute the address rdi + rsi * 2 into rax, without touching memory
 * - d: set eax to zero (a short encoding that also breaks dependencies)
 * - e: call a function, saving the return address in lr
 * - f: branch to .L6 if r1 is zero
 * - g: zero-extend a byte to 32 bits
 * - h: store r1 to the address in r0
 * - i: sign-extend the low 16 bits of r0 to 32 bits
 * - j: save a callee-saved register and the return address on the stack
 * - k: load the word at r3 + 4 and write r3 + 4 back to r3 (pre-indexed with writeback)
 * - l: compare two registers and loop back while they differ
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
    "?", /*  1: movl 4(%rdi), %eax */
    "?", /*  2: leaq (%rdi,%rsi,2), %rax */
    "?", /*  3: movzbl %al, %eax */
    "?", /*  4: cmpq %rsi, %rdi then jne .L7 */
    "?", /*  5: xorl %eax, %eax */
    "?", /*  6: ldr r2, [r3, #4]! */
    "?", /*  7: str r1, [r0] */
    "?", /*  8: bl sensor_read */
    "?", /*  9: bx lr */
    "?", /* 10: push {r4, lr} */
    "?", /* 11: cbz r1, .L6 */
    "?", /* 12: sxth r0, r0 */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xE70C2DE5u,
    0xE60C2C52u,
    0xE20C2606u,
    0xE90C310Bu,
    0xE10C2473u,
    0xEE0C38EAu,
    0xED0C3757u,
    0xE00C22E0u,
    0xE40C292Cu,
    0xEF0C3A7Du,
    0xE30C2799u,
    0xEC0C35C4u,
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

static void test_instruction_quiz(void) { check_answers(); }

int main(void) {
    test_instruction_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. In AT&T syntax, disp(base, index, scale) means base + index * scale + disp. lea computes that
 *    address and stops. mov goes to memory.
 *
 * 2. In Arm syntax, [r3, #4]! updates r3 first (pre-index with writeback), and [r3], #4 would load
 *    from r3 and then add 4 (post-index).
 *
 * 3. bl sets lr to the return address. A function that calls others must save lr (push {..., lr})
 *    and typically returns with pop {..., pc} instead of bx lr.
 */
