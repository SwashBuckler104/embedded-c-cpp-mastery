/*
 * Exercise 02 - warm-up (10 min) - Enum to string with a checked lookup table
 *
 * Diagnostics and logs need the name of a fault code. Write the table with designated
 * initialisers, so the order doesn't matter and a renumbered enum can't silently shift the
 * names, and make the lookup safe for any value, including values that aren't in the enum.
 *
 *     typedef enum {
 *         FAULT_NONE = 0,
 *         FAULT_OVERCURRENT = 1,
 *         FAULT_OVERTEMP = 2,
 *         FAULT_UNDERVOLT = 3,
 *         // 4..6 reserved
 *         FAULT_ENCODER = 7,
 *         FAULT_WATCHDOG = 8,
 *         FAULT_COUNT
 *     } fault_t;
 *
 *     const char *fault_name(fault_t f);   // "none", "overcurrent", "overtemp", "undervolt",
 *                                          // "encoder", "watchdog"; anything else: "unknown"
 *
 * RULES
 *   - A table lookup, not a switch.
 *   - Reserved values (holes) and out-of-range values, including negative ones cast to fault_t,
 *     return "unknown".
 *   - Never index outside the table (UBSan's bounds check and ASan are watching).
 *
 *   Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    FAULT_NONE = 0,
    FAULT_OVERCURRENT = 1,
    FAULT_OVERTEMP = 2,
    FAULT_UNDERVOLT = 3,
    /* 4..6 reserved */
    FAULT_ENCODER = 7,
    FAULT_WATCHDOG = 8,
    FAULT_COUNT
} fault_t;

/* ===================== YOUR CODE ===================== */

const char *fault_name(fault_t f) {
    /* TODO: designated-initialiser table plus range and hole checks */
    (void)f;
    return "unknown";
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static void test_known_values(void) {
    check_str(fault_name(FAULT_NONE), "none", __LINE__);
    check_str(fault_name(FAULT_OVERCURRENT), "overcurrent", __LINE__);
    check_str(fault_name(FAULT_OVERTEMP), "overtemp", __LINE__);
    check_str(fault_name(FAULT_UNDERVOLT), "undervolt", __LINE__);
    check_str(fault_name(FAULT_ENCODER), "encoder", __LINE__);
    check_str(fault_name(FAULT_WATCHDOG), "watchdog", __LINE__);
}

static void test_holes_and_out_of_range(void) {
    check_str(fault_name((fault_t)4), "unknown", __LINE__);
    check_str(fault_name((fault_t)6), "unknown", __LINE__);
    check_str(fault_name(FAULT_COUNT), "unknown", __LINE__);
    check_str(fault_name((fault_t)200), "unknown", __LINE__);
    check_str(fault_name((fault_t)-1), "unknown", __LINE__);
}

int main(void) {
    run("known values", test_known_values);
    run("holes and out of range", test_holes_and_out_of_range);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. static const char *const kNames[FAULT_COUNT] = { [FAULT_NONE] = "none", ... };. The holes are
 *    zero-initialised, which means NULL.
 *
 * 2. Convert to unsigned before the range check: (unsigned)f >= FAULT_COUNT also rejects negative
 *    values in one comparison.
 *
 * 3. After the range check, return kNames[f] ? kNames[f] : "unknown".
 */
