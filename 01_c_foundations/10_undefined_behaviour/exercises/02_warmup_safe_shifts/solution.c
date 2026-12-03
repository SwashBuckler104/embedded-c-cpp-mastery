/*
 * Solution 02 - Shifts without undefined behaviour
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t bit_u32(unsigned n) { return (n < 32u) ? (1u << n) : 0u; }

uint32_t shl_u32(uint32_t v, unsigned n) { return (n < 32u) ? (v << n) : 0u; }

uint32_t shr_u32(uint32_t v, unsigned n) { return (n < 32u) ? (v >> n) : 0u; }

uint32_t mask_lo(unsigned width) {
    if (width == 0u) {
        return 0u;
    }
    if (width >= 32u) {
        return 0xFFFFFFFFu;
    }
    return 0xFFFFFFFFu >> (32u - width);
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

static void test_bit_all_positions(void) {
    for (unsigned n = 0; n < 32; n++) {
        check_eq((uintmax_t)bit_u32(n), (uintmax_t)((uint64_t)1 << n), __LINE__);
    }
    check_eq((uintmax_t)bit_u32(32), 0, __LINE__);
    check_eq((uintmax_t)bit_u32(1000), 0, __LINE__);
}

static void test_shifts_large_counts(void) {
    check_eq((uintmax_t)shl_u32(0x80000001u, 1), 0x00000002u, __LINE__);
    check_eq((uintmax_t)shl_u32(1u, 31), 0x80000000u, __LINE__);
    check_eq((uintmax_t)shl_u32(1u, 32), 0, __LINE__);
    check_eq((uintmax_t)shr_u32(0x80000000u, 31), 1, __LINE__);
    check_eq((uintmax_t)shr_u32(0xFFFFFFFFu, 32), 0, __LINE__);
    check_eq((uintmax_t)shr_u32(0xFFFFFFFFu, 0), 0xFFFFFFFFu, __LINE__);
}

static void test_mask_widths(void) {
    check_eq((uintmax_t)mask_lo(0), 0, __LINE__);
    check_eq((uintmax_t)mask_lo(1), 1, __LINE__);
    check_eq((uintmax_t)mask_lo(12), 0xFFF, __LINE__);
    check_eq((uintmax_t)mask_lo(31), 0x7FFFFFFFu, __LINE__);
    check_eq((uintmax_t)mask_lo(32), 0xFFFFFFFFu, __LINE__);
}

int main(void) {
    run("bit all positions", test_bit_all_positions);
    run("shifts large counts", test_shifts_large_counts);
    run("mask widths", test_mask_widths);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
