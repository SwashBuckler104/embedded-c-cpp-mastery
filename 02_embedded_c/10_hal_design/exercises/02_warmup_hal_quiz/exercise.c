/*
 * Exercise 02 - warm-up (10 min) - Quiz: interfaces, handles and dependency injection in C
 *
 * True or false?
 *
 *   #   Statement
 *   1   Code outside filter.c can declare a variable of type struct filter if the header only
 *       says typedef struct filter filter_t;.
 *   2   A table of function pointers declared const can be placed in flash by the linker.
 *   3   Calling through a function pointer usually prevents the compiler from inlining the call.
 *   4   Converting a pointer to a struct into a pointer to its first member (and back) is
 *       well-defined in C.
 *   5   Comparing two unrelated pointers with < is well-defined in C.
 *   6   Dependency injection means a module receives its collaborators (bus, clock, logger)
 *       instead of reaching for globals or hardware directly.
 *   7   Link-time substitution (linking a fake .c instead of the real one in the checks build)
 *       has no run-time cost.
 *   8   A driver that keeps per-instance state in file-scope static variables works correctly
 *       with two instances.
 *   9   A callback registration API should take a void * context so the callback can find its
 *       own state without globals.
 *   10  A HAL interface should expose the vendor's register structs so applications can
 *       optimise freely.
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
    "?", /*  1: Code outside filter.c can declare a variable of type struct filter if the
            header only says typedef struct filter filter_t;. */
    "?", /*  2: A table of function pointers declared const can be placed in flash by the
            linker. */
    "?", /*  3: Calling through a function pointer usually prevents the compiler from
            inlining the call. */
    "?", /*  4: Converting a pointer to a struct into a pointer to its first member (and
            back) is well-defined in C. */
    "?", /*  5: Comparing two unrelated pointers with < is well-defined in C. */
    "?", /*  6: Dependency injection means a module receives its collaborators (bus, clock,
            logger) instead of reaching for globals or hardware directly. */
    "?", /*  7: Link-time substitution (linking a fake .c instead of the real one in the checks
            build) has no run-time cost. */
    "?", /*  8: A driver that keeps per-instance state in file-scope static variables works
            correctly with two instances. */
    "?", /*  9: A callback registration API should take a void * context so the callback can
            find its own state without globals. */
    "?", /* 10: A HAL interface should expose the vendor's register structs so applications
            can optimise freely. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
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

static void test_hal_quiz(void) { check_answers(); }

int main(void) {
    test_hal_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. An incomplete type can be pointed to but not instantiated: its size is unknown outside its
 *    defining file.
 *
 * 2. Exercise 05 is about statement 8. Statement 10 defeats the reason for having a HAL.
 */
