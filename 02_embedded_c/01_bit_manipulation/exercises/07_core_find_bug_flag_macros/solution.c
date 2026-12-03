/*
 * Solution 07 - Find the bug: status flags above bit 30
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define FAULT_UNDERVOLT 0
#define FAULT_OVERCURR 7
#define FAULT_OVERTEMP 30
#define FAULT_WATCHDOG 31
uint32_t fault_raise(uint32_t status, unsigned fault);

/* ===================== SOLUTION ===================== */

#define FLAG(n) (UINT32_C(1) << (n)) /* unsigned: bit 31 is just a bit */

uint32_t fault_raise(uint32_t status, unsigned fault) { return status | FLAG(fault); }

uint32_t fault_clear(uint32_t status, unsigned fault) { return status & ~FLAG(fault); }

bool fault_active(uint32_t status, unsigned fault) { return (status & FLAG(fault)) != 0u; }

uint8_t fault_summary(uint32_t status, uint8_t ignore_mask) {
    /* Work in uint32_t, then keep exactly the low 8 bits. */
    return (uint8_t)(status & ~(uint32_t)ignore_mask & 0xFFu);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void test_high_flags(void) {
    uint32_t s = 0;
    s = fault_raise(s, FAULT_WATCHDOG);
    s = fault_raise(s, FAULT_OVERTEMP);
    check_eq((uintmax_t)s, 0xC0000000u, __LINE__);
    check(fault_active(s, FAULT_WATCHDOG), __LINE__);
    s = fault_clear(s, FAULT_WATCHDOG);
    check_eq((uintmax_t)s, 0x40000000u, __LINE__);
    check(!fault_active(s, FAULT_WATCHDOG), __LINE__);
}

static void test_low_flags(void) {
    uint32_t s = fault_raise(0, FAULT_UNDERVOLT);
    s = fault_raise(s, FAULT_OVERCURR);
    check_eq((uintmax_t)s, 0x81u, __LINE__);
    check_eq((uintmax_t)fault_clear(s, FAULT_OVERCURR), 0x01u, __LINE__);
}

static void test_summary_is_low_byte_only(void) {
    check_eq((uintmax_t)fault_summary(0xC0000081u, 0x00), 0x81, __LINE__);
    check_eq((uintmax_t)fault_summary(0xC0000081u, 0x01), 0x80, __LINE__);
    /* high faults are not in the summary */
    check_eq((uintmax_t)fault_summary(0xFFFFFF00u, 0x00), 0x00, __LINE__);
}

int main(void) {
    run("high flags", test_high_flags);
    run("low flags", test_low_flags);
    run("summary is low byte only", test_summary_is_low_byte_only);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
