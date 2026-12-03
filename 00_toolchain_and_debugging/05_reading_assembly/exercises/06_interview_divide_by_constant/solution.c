/*
 * Solution 06 - Divide by a constant without dividing
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

/* x / 10 == (x * m) >> (32 + s) for m = ceil(2^(32+s) / 10). With s = 3:
 * m = ceil(2^35 / 10) = 0xCCCCCCCD, and the error term is small enough that
 * the result is exact for every 32-bit x. GCC and Clang emit exactly this. */
uint32_t div10_u32(uint32_t x) { return (uint32_t)(((uint64_t)x * 0xCCCCCCCDu) >> 35); }

uint32_t mod10_u32(uint32_t x) { return x - div10_u32(x) * 10u; }

/* x / 1000 == (x / 8) / 125, and x >> 3 is at most 8191. Then
 * m = ceil(2^20 / 125) = 8389 is exact for every 16-bit x (the checks test all
 * 65536), and 8191 * 8389 fits in 32 bits. A direct m = ceil(2^26 / 1000) is
 * also exact, but 65535 * 67109 overflows 32 bits. */
uint16_t div1000_u16(uint16_t x) { return (uint16_t)((((uint32_t)x >> 3) * 8389u) >> 20); }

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

static void test_div10_edges(void) {
    check_eq((uintmax_t)div10_u32(0), 0, __LINE__);
    check_eq((uintmax_t)div10_u32(9), 0, __LINE__);
    check_eq((uintmax_t)div10_u32(10), 1, __LINE__);
    check_eq((uintmax_t)div10_u32(99), 9, __LINE__);
    check_eq((uintmax_t)div10_u32(4294967295u), 429496729u, __LINE__);
    check_eq((uintmax_t)div10_u32(4294967290u), 429496729u, __LINE__);
    check_eq((uintmax_t)div10_u32(4294967289u), 429496728u, __LINE__);
}

static void test_div10_and_mod10_sampled_over_the_full_range(void) {
    uint32_t bad = 0;
    /* Every input near multiples of 10 is where an approximation fails first;
     * step through the whole range with a stride that visits all residues. */
    for (uint64_t x = 0; x <= UINT32_MAX; x += 9973) {
        uint32_t v = (uint32_t)x;
        bad += div10_u32(v) != v / 10u;
        bad += mod10_u32(v) != v % 10u;
        bad += div10_u32(v + 9u > v ? v + 9u : v) != (v + 9u > v ? v + 9u : v) / 10u;
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
}

static void test_div1000_exhaustive(void) {
    uint32_t bad = 0;
    for (uint32_t x = 0; x <= UINT16_MAX; x++) {
        bad += div1000_u16((uint16_t)x) != x / 1000u;
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("div10 edges", test_div10_edges);
    run("div10 and mod10 sampled over the range", test_div10_and_mod10_sampled_over_the_full_range);
    run("div1000 exhaustive", test_div1000_exhaustive);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
