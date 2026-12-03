/*
 * Solution 07 - Integer square root, and a Q16.16 square root
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint16_t isqrt32(uint32_t x) {
    uint32_t res = 0;
    uint32_t bit = 1u << 30; /* highest power of four in 32 bits */
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0u) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)res;
}

uint32_t isqrt64(uint64_t x) {
    uint64_t res = 0;
    uint64_t bit = 1ull << 62;
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0u) {
        if (x >= res + bit) {
            x -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)res;
}

uint32_t sqrt_q16(uint32_t x_q16) { return isqrt64((uint64_t)x_q16 << 16); }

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

static int exact32(uint32_t x, uint32_t r) {
    return (uint64_t)r * r <= x && ((uint64_t)r + 1) * (r + 1) > x;
}

static void test_isqrt32_small_and_special(void) {
    check_eq((uintmax_t)isqrt32(0), 0, __LINE__);
    check_eq((uintmax_t)isqrt32(1), 1, __LINE__);
    check_eq((uintmax_t)isqrt32(3), 1, __LINE__);
    check_eq((uintmax_t)isqrt32(4), 2, __LINE__);
    check_eq((uintmax_t)isqrt32(99), 9, __LINE__);
    check_eq((uintmax_t)isqrt32(100), 10, __LINE__);
    check_eq((uintmax_t)isqrt32(0xFFFFFFFFu), 65535, __LINE__);
    check_eq((uintmax_t)isqrt32(65535u * 65535u), 65535, __LINE__);
    check_eq((uintmax_t)isqrt32(65535u * 65535u - 1u), 65534, __LINE__);
}

static void test_isqrt32_exact_everywhere_sampled(void) {
    unsigned bad = 0;
    for (uint64_t x = 0; x <= 0xFFFFFFFFull; x += 65521u) {
        bad += !exact32((uint32_t)x, isqrt32((uint32_t)x));
    }
    for (uint32_t r = 0; r < 65536u; r += 7u) { /* around perfect squares */
        uint32_t sq = r * r;
        bad += !exact32(sq, isqrt32(sq));
        if (sq > 0) {
            bad += !exact32(sq - 1u, isqrt32(sq - 1u));
        }
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
}

static void test_isqrt64(void) {
    check_eq((uintmax_t)isqrt64(0), 0, __LINE__);
    check_eq((uintmax_t)isqrt64(1ull << 62), (uintmax_t)(1u << 31), __LINE__);
    check_eq((uintmax_t)isqrt64(0xFFFFFFFFFFFFFFFFull), 0xFFFFFFFFu, __LINE__);
    check_eq((uintmax_t)isqrt64(1000000000000ull), 1000000u, __LINE__);
    check_eq((uintmax_t)isqrt64(999999999999ull), 999999u, __LINE__);
}

static void test_sqrt_q16(void) {
    check_eq((uintmax_t)sqrt_q16(4u << 16), (uintmax_t)(2u << 16), __LINE__);   /* sqrt(4) = 2 */
    check_eq((uintmax_t)sqrt_q16(1u << 16), (uintmax_t)(1u << 16), __LINE__);
    /* sqrt(0.25) = 0.5 */
    check_eq((uintmax_t)sqrt_q16(1u << 14), (uintmax_t)(1u << 15), __LINE__);
    check_eq((uintmax_t)sqrt_q16(2u << 16), 92681u, __LINE__);     /* 1.41421 * 65536 = 92681.9 */
    /* sqrt(65536 - 2^-16) * 65536, floored */
    check_eq((uintmax_t)sqrt_q16(0xFFFFFFFFu), 16777215u, __LINE__);
}

int main(void) {
    run("isqrt32 small and special", test_isqrt32_small_and_special);
    run("isqrt32 exact everywhere sampled", test_isqrt32_exact_everywhere_sampled);
    run("isqrt64", test_isqrt64);
    run("sqrt q16", test_sqrt_q16);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
