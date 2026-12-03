/*
 * Exercise 01 - warm-up (10 min) - A message-ID generator
 *
 * Each outgoing telemetry message needs a sequence ID. Implement a generator that returns 1, 2,
 * 3, ... and wraps from UINT32_MAX back to 1 (0 is reserved to mean "no ID"). It also needs a
 * reset, for when the link reconnects.
 *
 *     uint32_t next_id(void);
 *     void reset_ids(void);      // the next call to next_id() returns 1
 *
 * RULES
 *   - No global visible to other files: the state must have internal linkage.
 *   - No heap.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint32_t next_id(void) {
    return 0; /* TODO */
}

void reset_ids(void) { /* TODO */ }

/* Test hook: pretend `last` was the most recently issued ID. */
void ids_set_last_for_test(uint32_t last) {
    (void)last; /* TODO: set your state variable */
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. A static local inside next_id would persist, but then reset_ids couldn't reach it. Where must
 *    the state live so that both functions can see it, but nothing else can?
 *
 * 2. A file-scope static uint32_t s_last_id; has static storage and internal linkage.
 *
 * 3. Unsigned overflow is well defined (it wraps modulo 2^32), so ++s_last_id going from
 *    UINT32_MAX to 0 is legal. Then skip 0.
 */
