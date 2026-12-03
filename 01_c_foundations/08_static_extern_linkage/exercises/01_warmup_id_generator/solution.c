/*
 * Solution 01 - A message-ID generator
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

/* File scope + static: shared by the functions below, invisible elsewhere. */
static uint32_t s_last_id;

uint32_t next_id(void) {
    s_last_id++;            /* unsigned wrap-around is well defined */
    if (s_last_id == 0u) {  /* 0 is reserved */
        s_last_id = 1u;
    }
    return s_last_id;
}

void reset_ids(void) { s_last_id = 0u; }

/* Test hook: pretend `last` was the most recently issued ID. */
void ids_set_last_for_test(uint32_t last) { s_last_id = last; }

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_sequence_starts_at_one(void) {
    reset_ids();
    check_eq((uintmax_t)next_id(), 1, __LINE__);
    check_eq((uintmax_t)next_id(), 2, __LINE__);
    check_eq((uintmax_t)next_id(), 3, __LINE__);
}

static void test_reset_restarts(void) {
    reset_ids();
    next_id();
    next_id();
    reset_ids();
    check_eq((uintmax_t)next_id(), 1, __LINE__);
}

static void test_wraps_skipping_zero(void) {
    ids_set_last_for_test(UINT32_MAX - 1u);
    check_eq((uintmax_t)next_id(), (uintmax_t)UINT32_MAX, __LINE__);
    check_eq((uintmax_t)next_id(), 1, __LINE__);
    check_eq((uintmax_t)next_id(), 2, __LINE__);
}

int main(void) {
    run("sequence starts at one", test_sequence_starts_at_one);
    run("reset restarts", test_reset_restarts);
    run("wraps skipping zero", test_wraps_skipping_zero);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
