/*
 * Solution 05 - Lowest bit, highest bit, next power of two
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint32_t lowest_set_bit(uint32_t x) { return x & (0u - x); }

int fls32(uint32_t x) {
    if (x == 0u) {
        return -1;
    }
    int n = 0;
    if (x >= (1u << 16)) { x >>= 16; n += 16; }
    if (x >= (1u << 8))  { x >>= 8;  n += 8; }
    if (x >= (1u << 4))  { x >>= 4;  n += 4; }
    if (x >= (1u << 2))  { x >>= 2;  n += 2; }
    if (x >= (1u << 1))  { n += 1; }
    return n;
}

int ctz32(uint32_t x) {
    /* The isolated lowest bit is a power of two; its index is its fls. */
    return fls32(lowest_set_bit(x));
}

uint32_t next_pow2(uint32_t x) {
    if (x <= 1u) {
        return 1u;
    }
    if (x > 0x80000000u) {
        return 0u; /* not representable */
    }
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1u;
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

static void test_edge_values(void) {
    check_eq((uintmax_t)lowest_set_bit(0), 0, __LINE__);
    check_eq((uintmax_t)lowest_set_bit(0x58u), 0x08u, __LINE__);
    check_eq((uintmax_t)lowest_set_bit(0x80000000u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)ctz32(0), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)fls32(0), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)ctz32(1), 0, __LINE__);
    check_eq((uintmax_t)fls32(1), 0, __LINE__);
    check_eq((uintmax_t)fls32(0xFFFFFFFFu), 31, __LINE__);
    check_eq((uintmax_t)ctz32(0x80000000u), 31, __LINE__);
}

static void test_next_pow2_values(void) {
    check_eq((uintmax_t)next_pow2(0), 1, __LINE__);
    check_eq((uintmax_t)next_pow2(1), 1, __LINE__);
    check_eq((uintmax_t)next_pow2(3), 4, __LINE__);
    check_eq((uintmax_t)next_pow2(64), 64, __LINE__);
    check_eq((uintmax_t)next_pow2(65), 128, __LINE__);
    check_eq((uintmax_t)next_pow2(0x80000000u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)next_pow2(0x80000001u), 0, __LINE__);
}

static void test_sweep_against_builtins(void) {
    uint32_t x = 1;
    for (int i = 0; i < 200000; i++) {
        x = x * 2654435761u + 7u;
        if (x == 0u) {
            continue;
        }
        if (ctz32(x) != __builtin_ctz(x) || fls32(x) != 31 - __builtin_clz(x)) {
            check_eq((uintmax_t)ctz32(x), (uintmax_t)__builtin_ctz(x), __LINE__);
            check_eq((uintmax_t)fls32(x), (uintmax_t)(31 - __builtin_clz(x)), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("edge values", test_edge_values);
    run("next pow2 values", test_next_pow2_values);
    run("sweep against builtins", test_sweep_against_builtins);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
