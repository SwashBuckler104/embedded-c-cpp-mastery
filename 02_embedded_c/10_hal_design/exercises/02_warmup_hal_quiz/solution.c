/*
 * Solution 02 - Quiz: interfaces, handles and dependency injection in C
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "false", /*  1: Code outside filter.c can declare a variable of type struct filter if the
                header only says typedef struct filter filter_t;. */
    "true",  /*  2: A table of function pointers declared const can be placed in flash by the
                linker. */
    "true",  /*  3: Calling through a function pointer usually prevents the compiler from
                inlining the call. */
    "true",  /*  4: Converting a pointer to a struct into a pointer to its first member (and
                back) is well-defined in C. */
    "false", /*  5: Comparing two unrelated pointers with < is well-defined in C. */
    "true",  /*  6: Dependency injection means a module receives its collaborators (bus,
                clock, logger) instead of reaching for globals or hardware directly. */
    "true",  /*  7: Link-time substitution (linking a fake .c instead of the real one in the
                test build) has no run-time cost. */
    "false", /*  8: A driver that keeps per-instance state in file-scope static variables
                works correctly with two instances. */
    "true",  /*  9: A callback registration API should take a void * context so the callback
                can find its own state without globals. */
    "false", /* 10: A HAL interface should expose the vendor's register structs so
                applications can optimise freely. */
};

/* ============ CHECKS (same as exercise.c) ============ */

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
