/*
 * Exercise 06 - interview (10-15 min) - Quiz: memory orders
 *
 * Answer true or false.
 *
 *   #   Statement
 *   1   memory_order_relaxed operations are still atomic: no tearing, and read-modify-writes
 *       don't lose updates.
 *   2   Every atomic object has a single total modification order that all threads agree on,
 *       even with relaxed operations.
 *   3   A release store, plus an acquire load that reads the value it stored, creates a
 *       happens-before relationship.
 *   4   A release store to atomic a synchronises with an acquire load of a different atomic b.
 *   5   In the store-buffering test (x=1; r1=y ‖ y=1; r2=x), r1 == r2 == 0 is allowed with
 *       release/acquire.
 *   6   In the same test, r1 == r2 == 0 is allowed with seq_cst.
 *   7   On x86-64, an acquire load compiles to a plain MOV.
 *   8   On x86-64, a seq_cst store compiles to a plain MOV.
 *   9   On a single-core Cortex-M, acquire/release still matter because they constrain compiler
 *       reordering.
 *   10  compare_exchange_weak may fail even when the current value equals the expected value.
 *   11  atomic_thread_fence(memory_order_release) followed by a relaxed store gives that store
 *       release-like ordering for the writes before the fence.
 *   12  volatile reads in one thread synchronise with volatile writes in another.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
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
    "?", /*  1: memory_order_relaxed operations are still atomic: no tearing, and read-
            modify-writes don't lose updates. */
    "?", /*  2: Every atomic object has a single total modification order that all threads
            agree on, even with relaxed operations. */
    "?", /*  3: A release store, plus an acquire load that reads the value it stored, creates
            a happens-before relationship. */
    "?", /*  4: A release store to atomic a synchronises with an acquire load of a different
            atomic b. */
    "?", /*  5: In the store-buffering test (x=1; r1=y ‖ y=1; r2=x), r1 == r2 == 0 is allowed
            with release/acquire. */
    "?", /*  6: In the same test, r1 == r2 == 0 is allowed with seq_cst. */
    "?", /*  7: On x86-64, an acquire load compiles to a plain MOV. */
    "?", /*  8: On x86-64, a seq_cst store compiles to a plain MOV. */
    "?", /*  9: On a single-core Cortex-M, acquire/release still matter because they
            constrain compiler reordering. */
    "?", /* 10: compare_exchange_weak may fail even when the current value equals the
            expected value. */
    "?", /* 11: atomic_thread_fence(memory_order_release) followed by a relaxed store gives
            that store release-like ordering for the writes before the fence. */
    "?", /* 12: volatile reads in one thread synchronise with volatile writes in another. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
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

static void test_memory_order_quiz(void) { check_answers(); }

int main(void) {
    test_memory_order_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Ordering is about other memory accesses. Atomicity is about the object itself.
 *
 * 2. x86 keeps loads and stores in order except store->load (the store buffer). Which ordering
 *    needs to forbid exactly that?
 *
 * 3. Look at ../../examples/store_buffering_litmus.cpp's output on your machine.
 */
