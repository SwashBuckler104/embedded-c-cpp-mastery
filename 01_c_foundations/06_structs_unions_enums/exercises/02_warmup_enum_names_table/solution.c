/*
 * Solution 02 - Enum to string with a checked lookup table
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

static const char *const kNames[FAULT_COUNT] = {
    [FAULT_NONE] = "none",         [FAULT_OVERCURRENT] = "overcurrent",
    [FAULT_OVERTEMP] = "overtemp", [FAULT_UNDERVOLT] = "undervolt",
    [FAULT_ENCODER] = "encoder",   [FAULT_WATCHDOG] = "watchdog",
};

const char *fault_name(fault_t f) {
    if ((unsigned)f >= FAULT_COUNT) { /* also catches negative values */
        return "unknown";
    }
    return kNames[f] != NULL ? kNames[f] : "unknown"; /* holes are NULL */
}

/* ============ CHECKS (same as exercise.c) ============ */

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
