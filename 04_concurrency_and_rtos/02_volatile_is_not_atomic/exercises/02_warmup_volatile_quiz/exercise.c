/*
 * Exercise 02 - warm-up (10 min) - Quiz: what does volatile guarantee?
 *
 * Answer true or false for each statement.
 *
 *   #   Statement
 *   1   Declaring a counter volatile makes counter++ atomic.
 *   2   volatile stops the compiler from keeping the variable's value in a register across
 *       accesses.
 *   3   A volatile access emits a hardware memory barrier instruction.
 *   4   The compiler keeps volatile accesses in program order relative to other volatile accesses.
 *   5   The compiler keeps volatile accesses in program order relative to non-volatile accesses.
 *   6   Reading an aligned volatile uint32_t written by an ISR is a single, untearable access
 *       on a Cortex-M3.
 *   7   Reading a volatile uint64_t written by an ISR on a Cortex-M4 can return a torn
 *       (half-old, half-new) value.
 *   8   In C11, a volatile variable written by one thread and read by another with no other
 *       synchronisation is a data race.
 *   9   volatile sig_atomic_t is the standard type for a flag set by a signal handler.
 *   10  A relaxed atomic increment can't tear or lose updates, but orders no other memory accesses.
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
    "?", /*  1: Declaring a counter volatile makes counter++ atomic. */
    "?", /*  2: volatile stops the compiler from keeping the variable's value in a register
            across accesses. */
    "?", /*  3: A volatile access emits a hardware memory barrier instruction. */
    "?", /*  4: The compiler keeps volatile accesses in program order relative to other
            volatile accesses. */
    "?", /*  5: The compiler keeps volatile accesses in program order relative to non-
            volatile accesses. */
    "?", /*  6: Reading an aligned volatile uint32_t written by an ISR is a single,
            untearable access on a Cortex-M3. */
    "?", /*  7: Reading a volatile uint64_t written by an ISR on a Cortex-M4 can return a
            torn (half-old, half-new) value. */
    "?", /*  8: In C11, a volatile variable written by one thread and read by another with no
            other synchronisation is a data race. */
    "?", /*  9: volatile sig_atomic_t is the standard type for a flag set by a signal
            handler. */
    "?", /* 10: A relaxed atomic increment can't tear or lose updates, but orders no other
            memory accesses. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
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

static void test_volatile_quiz(void) { check_answers(); }

int main(void) {
    test_volatile_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. volatile is about the compiler's treatment of accesses to one object. It says nothing about
 *    the CPU or other threads.
 *
 * 2. A 32-bit core moves 64-bit values in two 32-bit accesses, and an interrupt can land between
 *    them.
 *
 * 3. The C11 memory model doesn't treat volatile as synchronisation.
 */
