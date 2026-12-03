/*
 * Solution 07 - A robust `atoi`: parse an int32 without overflow
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool parse_i32(const char *s, int32_t *out) {
    bool negative = false;
    if (*s == '+' || *s == '-') {
        negative = (*s == '-');
        s++;
    }
    if (*s == '\0') {
        return false; /* empty, or a lone sign */
    }
    /* Accumulate the magnitude in uint32_t; the limit depends on the sign
     * because |INT32_MIN| = INT32_MAX + 1. Unsigned math cannot hit UB. */
    const uint32_t limit = negative ? 2147483648u : 2147483647u;
    uint32_t acc = 0;
    for (; *s != '\0'; s++) {
        if (*s < '0' || *s > '9') {
            return false;
        }
        const uint32_t d = (uint32_t)(*s - '0');
        if (acc > (limit - d) / 10u) {
            return false; /* acc * 10 + d would exceed the limit */
        }
        acc = acc * 10u + d;
    }
    if (negative) {
        /* -(int32_t)acc would overflow for 2147483648; go via the identity
         * -x == -(x - 1) - 1 which stays in range. */
        *out = (acc == 0u) ? 0 : -(int32_t)(acc - 1u) - 1;
    } else {
        *out = (int32_t)acc;
    }
    return true;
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
