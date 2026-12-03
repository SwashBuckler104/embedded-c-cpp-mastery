/*
 * Exercise 07 - interview (25-35 min) - A robust `atoi`: parse an int32 without overflow
 *
 * atoi has undefined behaviour on overflow and can't report errors, so every command parser on
 * a device ends up writing its own version. Implement a strict decimal parser.
 *
 *     // Accepts: optional '+' or '-', then one or more decimal digits, then the end of the string.
 *     // Rejects: empty strings, whitespace, junk, a lone sign, values outside int32_t.
 *     // On success stores the value and returns true.
 *     // On failure returns false and leaves *out alone.
 *     bool parse_i32(const char *s, int32_t *out);
 *
 * RULES
 *   - No strtol or atoi, no 64-bit accumulator. The checks run under UBSan, so overflowing even
 *     once aborts.
 *   - "-2147483648" must parse, and "2147483648" must fail.
 *   - Leading zeros are fine ("007" is 7).
 *
 *   Expected complexity: O(length).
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

/* ===================== YOUR CODE ===================== */

bool parse_i32(const char *s, int32_t *out) {
    (void)s;
    (void)out;
    return false; /* TODO */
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

static void ok(const char *s, int32_t want) {
    int32_t v = 999;
    check(parse_i32(s, &v), __LINE__);
    check_eq((uintmax_t)v, (uintmax_t)want, __LINE__);
}

static void bad(const char *s) {
    int32_t v = 999;
    check(!parse_i32(s, &v), __LINE__);
    check_eq((uintmax_t)v, 999, __LINE__);
}

static void test_valid_numbers(void) {
    ok("0", 0);
    ok("-0", 0);
    ok("+42", 42);
    ok("007", 7);
    ok("-1", -1);
    ok("2147483647", INT32_MAX);
    ok("-2147483648", INT32_MIN);
    ok("-2147483647", -2147483647);
    ok("000000000000000000123", 123);
}

static void test_rejected_input(void) {
    bad("");
    bad("-");
    bad("+");
    bad(" 1");
    bad("1 ");
    bad("12a");
    bad("0x10");
    bad("--1");
    bad("+-1");
}

static void test_out_of_range(void) {
    bad("2147483648");
    bad("-2147483649");
    bad("4294967296");
    bad("99999999999999999999");
    bad("21474836470");
}

int main(void) {
    run("valid numbers", test_valid_numbers);
    run("rejected input", test_rejected_input);
    run("out of range", test_out_of_range);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Before computing acc * 10 + d, check that it fits: acc > (LIMIT - d) / 10 means overflow.
 *
 * 2. INT32_MIN has no positive counterpart. One trick is to accumulate negatively (toward
 *    INT32_MIN) and flip the sign at the end for positive input. Another is to accumulate in
 *    uint32_t with a limit of 2147483648u for negative input and 2147483647u for positive.
 *
 * 3. Convert the digit with c - '0' after checking c >= '0' && c <= '9'. Don't use isdigit on a
 *    plain char that may be negative.
 *
 * FOLLOW-UP QUESTIONS
 *   - How would you add hex (0x) support? Base auto-detection like strtol?
 *   - What does strtol do on overflow (returns LONG_MAX/LONG_MIN and sets errno to ERANGE), and
 *     why is checking errno easy to get wrong?
 *   - Implement itoa for INT32_MIN without UB. (Negating it overflows.)
 */
