/*
 * Exercise 05 - core (10 min) - Find the bug: the fault counter that counts everything
 *
 * A battery monitor reports faults through a macro that logs the fault and bumps a counter:
 *
 * The diagnostics page shows a fault count that rises with every battery sample, even though
 * the log shows no faults at all. The code in exercise.c builds cleanly and the indentation
 * looks right. GCC did warn about it once, but someone silenced that warning to get the build
 * through, and Clang never warned at all. Fix it properly (remove the pragma too), without
 * changing how callers use the macro.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

enum { FAULT_LOW = 1, FAULT_HIGH = 2 };
#define LOW_MV 13200u
#define HIGH_MV 16900u
extern uint32_t g_fault_count;
extern uint32_t g_log_count;

/* ===================== YOUR CODE ===================== */

uint32_t g_fault_count;
uint32_t g_log_count;

void log_fault(int code) {
    (void)code;
    g_log_count++;
}

/* "Build fix": GCC complained about this macro, so the warning was turned off. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wmultistatement-macros"
#endif

#define REPORT_FAULT(code) log_fault(code); g_fault_count++

void battery_check(uint16_t mv) {
    if (mv < LOW_MV)
        REPORT_FAULT(FAULT_LOW);
    if (mv > HIGH_MV)
        REPORT_FAULT(FAULT_HIGH);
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

/*
 * HINTS (read one at a time)
 *
 * 1. Read the warning that was silenced: GCC's -Wmultistatement-macros is "macro expands to
 *    multiple statements". Then expand if (mv < LOW_MV) REPORT_FAULT(FAULT_LOW); by hand. How many
 *    statements does the if control?
 *
 * 2. Only log_fault(code); is inside the if. g_fault_count++ runs unconditionally.
 *
 * 3. Wrap multi-statement macros in do { ... } while (0). That makes one statement that still
 *    needs the trailing ;, and works with an unbraced if/else. Braces { ... } alone would break if
 *    (x) MACRO(); else .... Better still, make it a function.
 */
