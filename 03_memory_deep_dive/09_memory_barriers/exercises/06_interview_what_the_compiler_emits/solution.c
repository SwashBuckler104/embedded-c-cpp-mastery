/*
 * Solution 06 - Quiz: what does the compiler emit for C11 atomics?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "ldr",                   /*  1: Cortex-M4 | atomic_load_explicit(&x,
                                memory_order_relaxed) */
    "ldr, dmb ish",          /*  2: Cortex-M4 | atomic_load_explicit(&x,
                                memory_order_acquire) */
    "dmb ish, str",          /*  3: Cortex-M4 | atomic_store_explicit(&x, v,
                                memory_order_release) */
    "dmb ish, str, dmb ish", /*  4: Cortex-M4 | atomic_store_explicit(&x, v,
                                memory_order_seq_cst) */
    "dmb ish",               /*  5: Cortex-M4 | atomic_thread_fence(memory_order_seq_cst) */
    "ldar",                  /*  6: AArch64 | atomic_load_explicit(&x, memory_order_acquire) */
    "stlr",                  /*  7: AArch64 | atomic_store_explicit(&x, v,
                                memory_order_release) */
    "dmb ishld",             /*  8: AArch64 | atomic_thread_fence(memory_order_acquire) */
    "mov",                   /*  9: x86-64 | atomic_load_explicit(&x, memory_order_acquire) */
    "mov",                   /* 10: x86-64 | atomic_store_explicit(&x, v,
                                memory_order_release) */
    "xchg",                  /* 11: x86-64 | atomic_store_explicit(&x, v,
                                memory_order_seq_cst) */
    "none",                  /* 12: any | atomic_signal_fence(memory_order_seq_cst) */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0x546D48DDu,
    0x2DACA234u,
    0x5C2D7DD3u,
    0xEE96C26Eu,
    0xB5BFC8E8u,
    0x8529A2D2u,
    0xCF556FC8u,
    0xF63FED78u,
    0xD19E5C79u,
    0xD19E5C79u,
    0x12013031u,
    0xADA7AFDBu,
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

static void test_compiler_emits_quiz(void) { check_answers(); }

int main(void) {
    test_compiler_emits_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
