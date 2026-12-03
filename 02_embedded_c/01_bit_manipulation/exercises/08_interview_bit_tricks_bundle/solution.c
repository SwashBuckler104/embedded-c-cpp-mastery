/*
 * Solution 08 - The bit-trick round
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

bool is_pow2(uint32_t x) { return (x != 0u) & ((x & (x - 1u)) == 0u); }

void swap_xor(uint32_t *a, uint32_t *b) {
    if (a == b) {
        return; /* XOR-ing an object with itself would zero it */
    }
    *a ^= *b;
    *b ^= *a;
    *a ^= *b;
}

int32_t sign_extend(uint32_t v, unsigned bits) {
    if (bits >= 32u) {
        int32_t r;
        memcpy(&r, &v, sizeof r); /* reinterpret the bits: defined, no conversion */
        return r;
    }
    const uint32_t field = v & ((1u << bits) - 1u);
    const uint32_t m = 1u << (bits - 1u);
    /* field ^ m is in [0, 2^bits) and m <= 2^30, so both fit in int32_t and
     * the subtraction cannot overflow. */
    return (int32_t)(field ^ m) - (int32_t)m;
}

uint32_t round_up8(uint32_t x) {
    const uint32_t low = x & 7u;
    uint32_t hi = x >> 3;
    if (low != 0u) {
        /* increment hi with bitwise ops: flip trailing ones and the first zero */
        uint32_t carry = 1u;
        while (carry != 0u) {
            const uint32_t next = (hi & carry) << 1;
            hi ^= carry;
            carry = next;
        }
    }
    return hi << 3;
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

static void test_pow2(void) {
    check(!is_pow2(0), __LINE__);
    check(is_pow2(1), __LINE__);
    check(is_pow2(0x80000000u), __LINE__);
    check(!is_pow2(0xFFFFFFFFu), __LINE__);
    check(!is_pow2(6), __LINE__);
    for (unsigned i = 0; i < 32; i++) {
        check(is_pow2(1u << i), __LINE__);
    }
}

static void test_xor_swap_distinct_and_same(void) {
    uint32_t a = 0x1234u;
    uint32_t b = 0xABCDu;
    swap_xor(&a, &b);
    check_eq((uintmax_t)a, 0xABCDu, __LINE__);
    check_eq((uintmax_t)b, 0x1234u, __LINE__);
    uint32_t c = 42u;
    swap_xor(&c, &c);
    check_eq((uintmax_t)c, 42u, __LINE__);
}

static void test_sign_extension(void) {
    check_eq((uintmax_t)sign_extend(0xFFEu, 12), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)sign_extend(0x7FFu, 12), 2047, __LINE__);
    check_eq((uintmax_t)sign_extend(0x800u, 12), (uintmax_t)(-2048), __LINE__);
    /* bits above the field ignored */
    check_eq((uintmax_t)sign_extend(0xABCDEFFEu, 12), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)sign_extend(1u, 1), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)sign_extend(0u, 1), 0, __LINE__);
    check_eq((uintmax_t)sign_extend(0xFFFFFFFFu, 32), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)sign_extend(0x80000000u, 32), (uintmax_t)INT32_MIN, __LINE__);
    check_eq((uintmax_t)sign_extend(0x40000000u, 31), (uintmax_t)(-1073741824), __LINE__);
}

static void test_round_up_to_8(void) {
    check_eq((uintmax_t)round_up8(0), 0, __LINE__);
    check_eq((uintmax_t)round_up8(1), 8, __LINE__);
    check_eq((uintmax_t)round_up8(8), 8, __LINE__);
    check_eq((uintmax_t)round_up8(9), 16, __LINE__);
    check_eq((uintmax_t)round_up8(0xFFFFFFF1u), 0xFFFFFFF8u, __LINE__);
    for (uint32_t x = 0; x < 5000; x++) {
        if (round_up8(x) != ((x + 7u) & ~7u)) {
            check_eq((uintmax_t)round_up8(x), (uintmax_t)((x + 7u) & ~7u), __LINE__);
            return;
        }
    }
}

int main(void) {
    run("pow2", test_pow2);
    run("xor swap distinct and same", test_xor_swap_distinct_and_same);
    run("sign extension", test_sign_extension);
    run("round up to 8", test_round_up_to_8);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
