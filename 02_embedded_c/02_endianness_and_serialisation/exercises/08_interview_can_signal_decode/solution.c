/*
 * Solution 08 - Decode CAN signals in Intel and Motorola byte order
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

static uint64_t mask_of(unsigned length) {
    return (length >= 64u) ? ~0ull : ((1ull << length) - 1ull);
}

uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length) {
    uint64_t frame = 0;
    for (int i = 7; i >= 0; i--) {
        frame = (frame << 8) | data[i]; /* little-endian assembly */
    }
    return (frame >> start_bit) & mask_of(length);
}

uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length) {
    uint64_t r = 0;
    unsigned pos = start_bit;
    for (unsigned i = 0; i < length; i++) {
        const unsigned bit = (unsigned)(data[pos / 8u] >> (pos % 8u)) & 1u;
        r = (r << 1) | bit;
        if (i + 1u < length) {
            pos = (pos % 8u == 0u) ? pos + 15u : pos - 1u; /* next byte's MSB, or next lower bit */
        }
    }
    return r;
}

int64_t can_to_signed(uint64_t raw, unsigned length) {
    const uint64_t mask = mask_of(length);
    const uint64_t v = raw & mask;
    const uint64_t sign = 1ull << (length - 1u);
    if ((v & sign) == 0u) {
        return (int64_t)v; /* < 2^63: fits */
    }
    /* negative: value = -(two's complement magnitude) = -((~v & mask) + 1) */
    return -(int64_t)(~v & mask) - 1;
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

static const uint8_t kFrame[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x88};

static void test_intel_known(void) {
    check_eq((uintmax_t)can_get_intel(kFrame, 0, 16), 0x0201u, __LINE__);
    check_eq((uintmax_t)can_get_intel(kFrame, 4, 8), 0x20u, __LINE__);
    check_eq((uintmax_t)can_get_intel(kFrame, 56, 8), 0x88u, __LINE__);
    check_eq((uintmax_t)can_get_intel(kFrame, 0, 64), 0x8807060504030201ull, __LINE__);
    check_eq((uintmax_t)can_get_intel(kFrame, 63, 1), 1u, __LINE__);
}

static void test_motorola_known(void) {
    check_eq((uintmax_t)can_get_motorola(kFrame, 7, 16), 0x0102u, __LINE__);
    check_eq((uintmax_t)can_get_motorola(kFrame, 3, 8), 0x10u, __LINE__);
    check_eq((uintmax_t)can_get_motorola(kFrame, 7, 64), 0x0102030405060788ull, __LINE__);
    check_eq((uintmax_t)can_get_motorola(kFrame, 0, 1), 1u, __LINE__);
    check_eq((uintmax_t)can_get_motorola(kFrame, 63, 1), 1u, __LINE__);
}

static void test_signed_conversion(void) {
    check_eq((uintmax_t)can_to_signed(0xFFu, 8), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)can_to_signed(0x80u, 8), (uintmax_t)(-128), __LINE__);
    check_eq((uintmax_t)can_to_signed(0x7Fu, 8), 127, __LINE__);
    check_eq((uintmax_t)can_to_signed(0xFFFFFFFFFFFFFFFFull, 64), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)can_to_signed(0x8000000000000000ull, 64), (uintmax_t)INT64_MIN, __LINE__);
    check_eq((uintmax_t)can_to_signed(0x1F00u, 8), 0, __LINE__); /* bits above length ignored */
    check_eq((uintmax_t)can_to_signed(1u, 1), (uintmax_t)(-1), __LINE__);
}

static void test_round_trip_motorola_signals(void) {
    /* A 12-bit signal at start bit 15 (byte 1 MSB) spans byte 1 and the top of byte 2. */
    const uint8_t f[8] = {0, 0xAB, 0xC0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get_motorola(f, 15, 12), 0xABCu, __LINE__);
    check_eq((uintmax_t)can_to_signed(can_get_motorola(f, 15, 12), 12),
             (uintmax_t)((int64_t)0xABC - 4096), __LINE__);
}

int main(void) {
    run("intel known", test_intel_known);
    run("motorola known", test_motorola_known);
    run("signed conversion", test_signed_conversion);
    run("round trip motorola signals", test_round_trip_motorola_signals);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
