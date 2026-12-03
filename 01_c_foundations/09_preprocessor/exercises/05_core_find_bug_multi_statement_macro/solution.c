/*
 * Solution 05 - Find the bug: the fault counter that counts everything
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

enum { FAULT_LOW = 1, FAULT_HIGH = 2 };
#define LOW_MV 13200u
#define HIGH_MV 16900u
extern uint32_t g_fault_count;
extern uint32_t g_log_count;

/* ===================== SOLUTION ===================== */

uint32_t g_fault_count;
uint32_t g_log_count;

void log_fault(int code) {
    (void)code;
    g_log_count++;
}

/* Bug was: the macro expanded to two statements, so an unbraced if only
 * controlled the first one and the counter incremented on every call.
 * do { } while (0) makes it a single statement. */
#define REPORT_FAULT(code)  \
    do {                    \
        log_fault(code);    \
        g_fault_count++;    \
    } while (0)

void battery_check(uint16_t mv) {
    if (mv < LOW_MV)
        REPORT_FAULT(FAULT_LOW);
    if (mv > HIGH_MV)
        REPORT_FAULT(FAULT_HIGH);
}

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

static void test_normal_samples_report_nothing(void) {
    g_fault_count = 0;
    g_log_count = 0;
    battery_check(15000);
    battery_check(16800);
    check_eq((uintmax_t)g_fault_count, 0, __LINE__);
    check_eq((uintmax_t)g_log_count, 0, __LINE__);
}

static void test_each_fault_counted_once(void) {
    g_fault_count = 0;
    g_log_count = 0;
    battery_check(13000);
    battery_check(17000);
    battery_check(15000);
    check_eq((uintmax_t)g_fault_count, 2, __LINE__);
    check_eq((uintmax_t)g_log_count, 2, __LINE__);
}

int main(void) {
    run("normal samples report nothing", test_normal_samples_report_nothing);
    run("each fault counted once", test_each_fault_counted_once);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
