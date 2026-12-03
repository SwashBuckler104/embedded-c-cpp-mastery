/*
 * Solution 06 - Reverse the bits of a word
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

uint8_t reverse8_table(uint8_t x) {
    static const uint8_t rev4[16] = {0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE,
                                     0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};
    return (uint8_t)((rev4[x & 0x0Fu] << 4) | rev4[x >> 4]);
}

uint32_t reverse32_loop(uint32_t x) {
    uint32_t r = 0;
    for (int i = 0; i < 32; i++) {
        r = (r << 1) | (x & 1u);
        x >>= 1;
    }
    return r;
}

uint32_t reverse32_swap(uint32_t x) {
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4);
    x = ((x >> 8) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8);
    return (x >> 16) | (x << 16);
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

static uint32_t ref32(uint32_t x) {
    uint32_t r = 0;
    for (unsigned i = 0; i < 32; i++) {
        if (x & (1u << i)) {
            r |= 1u << (31u - i);
        }
    }
    return r;
}

static void test_known_values(void) {
    check_eq((uintmax_t)reverse8_table(0x01), 0x80, __LINE__);
    check_eq((uintmax_t)reverse8_table(0xB4), 0x2D, __LINE__);
    check_eq((uintmax_t)reverse32_loop(1u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)reverse32_swap(0x00000001u), 0x80000000u, __LINE__);
    check_eq((uintmax_t)reverse32_swap(0x12345678u), 0x1E6A2C48u, __LINE__);
    check_eq((uintmax_t)reverse32_loop(0xFFFF0000u), 0x0000FFFFu, __LINE__);
}

static void test_all_bytes(void) {
    for (unsigned b = 0; b < 256; b++) {
        check_eq((uintmax_t)reverse8_table((uint8_t)b), (uintmax_t)(ref32(b) >> 24), __LINE__);
    }
}

static void test_random_words(void) {
    uint32_t x = 0x9E3779B9u;
    for (int i = 0; i < 50000; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        if (reverse32_loop(x) != ref32(x) || reverse32_swap(x) != ref32(x)) {
            check_eq((uintmax_t)reverse32_loop(x), (uintmax_t)ref32(x), __LINE__);
            check_eq((uintmax_t)reverse32_swap(x), (uintmax_t)ref32(x), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("known values", test_known_values);
    run("all bytes", test_all_bytes);
    run("random words", test_random_words);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
