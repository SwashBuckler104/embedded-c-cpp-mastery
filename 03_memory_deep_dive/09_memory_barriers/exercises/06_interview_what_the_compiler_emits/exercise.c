/*
 * Exercise 06 - interview (15 min) - Quiz: what does the compiler emit for C11 atomics?
 *
 * For each operation on an atomic_int, write the instructions an optimising compiler emits,
 * ignoring address calculation and the return. These were checked with GCC 10 for Cortex-M4
 * (-mcpu=cortex-m4 -mthumb -O2), Clang 14 for AArch64, and GCC 11 and Clang 14 for x86-64.
 *
 * Write the mnemonics in order, separated by , , including a barrier's option where it has one
 * (dmb ish). Write none if no instruction is needed.
 *
 *   #   Target     Operation
 *   1   Cortex-M4  atomic_load_explicit(&x, memory_order_relaxed)
 *   2   Cortex-M4  atomic_load_explicit(&x, memory_order_acquire)
 *   3   Cortex-M4  atomic_store_explicit(&x, v, memory_order_release)
 *   4   Cortex-M4  atomic_store_explicit(&x, v, memory_order_seq_cst)
 *   5   Cortex-M4  atomic_thread_fence(memory_order_seq_cst)
 *   6   AArch64    atomic_load_explicit(&x, memory_order_acquire)
 *   7   AArch64    atomic_store_explicit(&x, v, memory_order_release)
 *   8   AArch64    atomic_thread_fence(memory_order_acquire)
 *   9   x86-64     atomic_load_explicit(&x, memory_order_acquire)
 *   10  x86-64     atomic_store_explicit(&x, v, memory_order_release)
 *   11  x86-64     atomic_store_explicit(&x, v, memory_order_seq_cst)
 *   12  any        atomic_signal_fence(memory_order_seq_cst)
 *
 * Format example: 3 dmb ish, str. Check your answers yourself with -S (see the lesson).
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
    "?", /*  1: Cortex-M4 | atomic_load_explicit(&x, memory_order_relaxed) */
    "?", /*  2: Cortex-M4 | atomic_load_explicit(&x, memory_order_acquire) */
    "?", /*  3: Cortex-M4 | atomic_store_explicit(&x, v, memory_order_release) */
    "?", /*  4: Cortex-M4 | atomic_store_explicit(&x, v, memory_order_seq_cst) */
    "?", /*  5: Cortex-M4 | atomic_thread_fence(memory_order_seq_cst) */
    "?", /*  6: AArch64 | atomic_load_explicit(&x, memory_order_acquire) */
    "?", /*  7: AArch64 | atomic_store_explicit(&x, v, memory_order_release) */
    "?", /*  8: AArch64 | atomic_thread_fence(memory_order_acquire) */
    "?", /*  9: x86-64 | atomic_load_explicit(&x, memory_order_acquire) */
    "?", /* 10: x86-64 | atomic_store_explicit(&x, v, memory_order_release) */
    "?", /* 11: x86-64 | atomic_store_explicit(&x, v, memory_order_seq_cst) */
    "?", /* 12: any | atomic_signal_fence(memory_order_seq_cst) */
};

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Armv7 has no load-acquire or store-release instructions, so acquire is "load, then barrier"
 *    and release is "barrier, then store". AArch64 has dedicated ones: ldar and stlr.
 *
 * 2. x86-64 is strongly ordered (TSO): ordinary loads already have acquire semantics and ordinary
 *    stores release semantics. Only store-then-load ordering needs more, so a seq_cst store uses
 *    an implicitly locked exchange.
 */
