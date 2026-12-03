/*
 * Solution 01 - Quiz: what does each instruction do?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "b", /*  1: movl 4(%rdi), %eax */
    "c", /*  2: leaq (%rdi,%rsi,2), %rax */
    "g", /*  3: movzbl %al, %eax */
    "l", /*  4: cmpq %rsi, %rdi then jne .L7 */
    "d", /*  5: xorl %eax, %eax */
    "k", /*  6: ldr r2, [r3, #4]! */
    "h", /*  7: str r1, [r0] */
    "e", /*  8: bl sensor_read */
    "a", /*  9: bx lr */
    "j", /* 10: push {r4, lr} */
    "f", /* 11: cbz r1, .L6 */
    "i", /* 12: sxth r0, r0 */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
