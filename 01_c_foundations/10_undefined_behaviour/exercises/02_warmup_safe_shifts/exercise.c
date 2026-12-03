/*
 * Exercise 02 - warm-up (10 min) - Shifts without undefined behaviour
 *
 * Shifts look harmless, but three of their cases are undefined: shifting by a negative count,
 * shifting by a count ≥ the operand's width, and left-shifting a signed value into or past the
 * sign bit. Implement helpers that define every case.
 *
 *     uint32_t bit_u32(unsigned n);              // 1 << n for n < 32, else 0
 *     uint32_t shl_u32(uint32_t v, unsigned n);  // v << n, or 0 when n >= 32
 *     uint32_t shr_u32(uint32_t v, unsigned n);  // v >> n, or 0 when n >= 32
 *     // low width bits set, width in 0..32 (32 -> 0xFFFFFFFF)
 *     uint32_t mask_lo(unsigned width);
 *
 * RULES
 *   - Run under UBSan (asan-ubsan preset). Any UB aborts the checks.
 *   - mask_lo(32) is the classic trap: (1u << 32) - 1 is UB.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint32_t bit_u32(unsigned n) { return (uint32_t)(1 << n); /* TODO: UB for n == 31 and n >= 32 */ }

uint32_t shl_u32(uint32_t v, unsigned n) { return v << n; /* TODO */ }

uint32_t shr_u32(uint32_t v, unsigned n) { return v >> n; /* TODO */ }

uint32_t mask_lo(unsigned width) { return (1u << width) - 1u; /* TODO */ }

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

/*
 * HINTS (read one at a time)
 *
 * 1. 1 << 31 with a plain 1 is a signed shift into the sign bit, which is UB in C (C++20 made it
 *    defined). Use 1u.
 *
 * 2. Test n >= 32 before shifting.
 *
 * 3. mask_lo(width): for width == 0 return 0, otherwise 0xFFFFFFFFu >> (32 - width). That shift
 *    count is in 0..31, so it's always valid.
 */
