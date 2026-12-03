/*
 * Exercise 07 - core (10-15 min) - Find the bug: status flags above bit 30
 *
 * A driver reports fault flags as bits of a 32-bit status word. It worked until someone added
 * FAULT_WATCHDOG at bit 31 and FAULT_OVERTEMP at bit 30. Now UBSan aborts with left shift of 1
 * by 31 places cannot be represented in type 'int', and the 8-bit "summary byte" also comes out
 * wrong. Fix exercise.c. The flag numbers and the API above are fixed.
 *
 *     #define FAULT_UNDERVOLT  0
 *     #define FAULT_OVERCURR   7
 *     #define FAULT_OVERTEMP  30
 *     #define FAULT_WATCHDOG  31
 *
 *     uint32_t fault_raise(uint32_t status, unsigned fault);
 *     uint32_t fault_clear(uint32_t status, unsigned fault);
 *     bool     fault_active(uint32_t status, unsigned fault);
 *     // Low byte of the status, with the given bits (0..7) masked off.
 *     uint8_t  fault_summary(uint32_t status, uint8_t ignore_mask);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define FAULT_UNDERVOLT 0
#define FAULT_OVERCURR 7
#define FAULT_OVERTEMP 30
#define FAULT_WATCHDOG 31
uint32_t fault_raise(uint32_t status, unsigned fault);

/* ===================== YOUR CODE ===================== */

#define FLAG(n) (1 << (n))

uint32_t fault_raise(uint32_t status, unsigned fault) { return status | (uint32_t)FLAG(fault); }

uint32_t fault_clear(uint32_t status, unsigned fault) { return status & (uint32_t)~FLAG(fault); }

bool fault_active(uint32_t status, unsigned fault) {
    return (status & (uint32_t)FLAG(fault)) != 0u;
}

uint8_t fault_summary(uint32_t status, uint8_t ignore_mask) {
    /* keep the low byte, drop the ignored bits */
    const uint32_t low = status & (uint32_t)~ignore_mask;
    return (uint8_t)(low > 0xFFu ? 0xFFu : low);
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. What is the type of the literal 1? And of 1 << 31?
 *
 * 2. In fault_summary, ~ignore_mask is computed after ignore_mask is promoted to int. What are the
 *    upper 24 bits of the result?
 *
 * 3. Use 1u << n (or UINT32_C(1) << n). In the summary, mask down to 8 bits after the AND, and
 *    make the final narrowing explicit.
 */
