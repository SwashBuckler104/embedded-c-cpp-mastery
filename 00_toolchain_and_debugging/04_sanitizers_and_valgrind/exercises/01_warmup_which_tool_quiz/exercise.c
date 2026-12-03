/*
 * Exercise 01 - warm-up (10 min) - Quiz: which tool catches it?
 *
 * For each bug, name the first-choice tool that reports it reliably at run time:
 *
 * - asan: AddressSanitizer (heap, stack and global out-of-bounds, use after free or return or
 *   scope, double free)
 * - lsan: LeakSanitizer (leaks at exit; part of ASan on Linux)
 * - ubsan: UndefinedBehaviorSanitizer (arithmetic UB, bad shifts, misaligned pointers, bounds
 *   of known-size arrays)
 * - tsan: ThreadSanitizer (data races, lock-order inversions)
 * - msan: MemorySanitizer (reads of uninitialised memory; Clang only)
 * - valgrind: Valgrind Memcheck (uninstrumented binaries: invalid heap accesses, uninitialised
 *   reads, leaks)
 * - none: none of these detect it reliably
 *
 *   #   Bug
 *   1   writing one element past the end of a malloc'd array
 *   2   int x = INT_MAX; x++;
 *   3   two threads incrementing a shared counter without a lock
 *   4   branching on a local variable that was never initialised (Clang build available)
 *   5   forgetting to free on an error path
 *   6   uint32_t v = 1u << 32; with a run-time shift count
 *   7   reading a struct member after free(obj)
 *   8   the same bug as 4, but you only have a release binary built by someone else,
 *       without any sanitizer
 *   9   i = i++ + 1;
 *   10  dereferencing a uint32_t * that points to an odd address
 *   11  a missing volatile on a flag set by an ISR (single-core MCU code tested on the host)
 *   12  returning the address of a local variable and reading through it after the call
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
    "?", /*  1: writing one element past the end of a malloc'd array */
    "?", /*  2: int x = INT_MAX; x++; */
    "?", /*  3: two threads incrementing a shared counter without a lock */
    "?", /*  4: branching on a local variable that was never initialised (Clang build
            available) */
    "?", /*  5: forgetting to free on an error path */
    "?", /*  6: uint32_t v = 1u << 32; with a run-time shift count */
    "?", /*  7: reading a struct member after free(obj) */
    "?", /*  8: the same bug as 4, but you only have a release binary built by someone else,
            without any sanitizer */
    "?", /*  9: i = i++ + 1; */
    "?", /* 10: dereferencing a uint32_t * that points to an odd address */
    "?", /* 11: a missing volatile on a flag set by an ISR (single-core MCU code tested on
            the host) */
    "?", /* 12: returning the address of a local variable and reading through it after the
            call */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xFEC3995Eu,
    0xA721B39Cu,
    0xE5C2FC57u,
    0xF6075EDAu,
    0x4E0E221Fu,
    0xA721B39Cu,
    0xFEC3995Eu,
    0xC19D8D6Au,
    0xADA7AFDBu,
    0xA721B39Cu,
    0xADA7AFDBu,
    0xFEC3995Eu,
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

static void test_which_tool_quiz(void) { check_answers(); }

int main(void) {
    test_which_tool_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. ASan doesn't track whether memory is initialised, only whether it's addressable. That's
 *    MSan's job (instrumented builds) or Valgrind's (any binary, much slower).
 *
 * 2. Unsequenced modification is undefined, but no sanitizer models evaluation order. Only
 *    compiler warnings catch it.
 *
 * 3. A missing volatile is a compiler optimisation problem, not a memory error or a race between
 *    two threads that TSan can see. Review and reading the generated code find it.
 */
