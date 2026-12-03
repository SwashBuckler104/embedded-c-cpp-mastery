/*
 * Solution 02 - Byte swaps
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint16_t bswap16(uint16_t x) { return (uint16_t)((x << 8) | (x >> 8)); }

uint32_t bswap32(uint32_t x) {
    return ((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8) | ((x & 0x00FF0000u) >> 8) |
           ((x & 0xFF000000u) >> 24);
}

uint64_t bswap64(uint64_t x) {
    const uint32_t lo = (uint32_t)(x & 0xFFFFFFFFu);
    const uint32_t hi = (uint32_t)(x >> 32);
    return ((uint64_t)bswap32(lo) << 32) | bswap32(hi);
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

static void test_known_values(void) {
    check_eq((uintmax_t)bswap16(0xABCDu), 0xCDABu, __LINE__);
    check_eq((uintmax_t)bswap32(0x11223344u), 0x44332211u, __LINE__);
    check_eq((uintmax_t)bswap64(0x0102030405060708ull), 0x0807060504030201ull, __LINE__);
    check_eq((uintmax_t)bswap16(0x00FFu), 0xFF00u, __LINE__);
}

static void test_random_against_builtins(void) {
    uint64_t s = 0x9E3779B97F4A7C15ull;
    for (int i = 0; i < 20000; i++) {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        const uint32_t w = (uint32_t)s;
        const uint16_t h = (uint16_t)s;
        if (bswap64(s) != __builtin_bswap64(s) || bswap32(w) != __builtin_bswap32(w) ||
            bswap16(h) != __builtin_bswap16(h)) {
            check_eq((uintmax_t)bswap64(s), (uintmax_t)__builtin_bswap64(s), __LINE__);
            check_eq((uintmax_t)bswap32(w), (uintmax_t)__builtin_bswap32(w), __LINE__);
            check_eq((uintmax_t)bswap16(h), (uintmax_t)__builtin_bswap16(h), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("known values", test_known_values);
    run("random against builtins", test_random_against_builtins);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
