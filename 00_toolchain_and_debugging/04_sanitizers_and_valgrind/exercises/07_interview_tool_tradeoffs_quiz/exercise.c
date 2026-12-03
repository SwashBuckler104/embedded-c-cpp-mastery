/*
 * Exercise 07 - interview (10 min) - Quiz: sanitizer and Valgrind trade-offs
 *
 * True or false, for GCC/Clang sanitizers and Valgrind Memcheck on x86-64 Linux?
 *
 *   #   Statement
 *   1   ASan and TSan can be enabled together in one build.
 *   2   ASan and UBSan are commonly enabled together in one build.
 *   3   ASan typically slows a program down by roughly 2x and uses noticeably more memory.
 *   4   Valgrind Memcheck needs the program to be recompiled with special flags.
 *   5   Valgrind Memcheck typically slows a program down by 10-50x.
 *   6   MemorySanitizer gives reliable results even if some linked libraries weren't built with it.
 *   7   ASan detects reads of uninitialised heap memory.
 *   8   A clean sanitizer run proves the code has no memory errors.
 *   9   Sanitizers can run directly on a Cortex-M microcontroller.
 *   10  Host-testing the hardware-independent firmware logic under sanitizers is a common
 *       embedded practice.
 *   11  TSan can detect a data race even if, in that particular run, the racing accesses
 *       didn't actually corrupt anything.
 *   12  An optimised build can make ASan miss a bug, because the optimiser deleted the
 *       faulty access.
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
    "?", /*  1: ASan and TSan can be enabled together in one build. */
    "?", /*  2: ASan and UBSan are commonly enabled together in one build. */
    "?", /*  3: ASan typically slows a program down by roughly 2x and uses noticeably more
            memory. */
    "?", /*  4: Valgrind Memcheck needs the program to be recompiled with special flags. */
    "?", /*  5: Valgrind Memcheck typically slows a program down by 10-50x. */
    "?", /*  6: MemorySanitizer gives reliable results even if some linked libraries weren't
            built with it. */
    "?", /*  7: ASan detects reads of uninitialised heap memory. */
    "?", /*  8: A clean sanitizer run proves the code has no memory errors. */
    "?", /*  9: Sanitizers can run directly on a Cortex-M microcontroller. */
    "?", /* 10: Host-testing the hardware-independent firmware logic under sanitizers is a
            common embedded practice. */
    "?", /* 11: TSan can detect a data race even if, in that particular run, the racing
            accesses didn't actually corrupt anything. */
    "?", /* 12: An optimised build can make ASan miss a bug, because the optimiser deleted
            the faulty access. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x0B069958u,
    0x0B069958u,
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

static void test_tool_tradeoffs_quiz(void) { check_answers(); }

int main(void) {
    test_tool_tradeoffs_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. ASan, TSan and MSan each need their own shadow memory layout, so at most one of them per
 *    build. UBSan's checks are inline and combine with any of them.
 *
 * 2. Valgrind runs your unmodified binary on a synthetic CPU, which is why it needs no rebuild and
 *    is so slow. MSan, by contrast, must see every write: uninstrumented code produces false
 *    reports.
 *
 * 3. TSan reasons about happens-before relationships, not observed corruption. Every sanitizer
 *    only checks the paths a particular run actually executed, as compiled in that build.
 */
