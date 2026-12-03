/*
 * Exercise 05 - core (30-40 min) - Pack and unpack CAN signals (Intel and Motorola bit order)
 *
 * A classic CAN frame carries up to 8 data bytes. A signal database (a DBC file) describes each
 * signal by a start bit, a length and a byte order, and tools generate the packing code from
 * it. Writing that code by hand is a classic task, and the Motorola order is where it goes
 * wrong.
 *
 * Bits are numbered byte * 8 + bit, with bit 0 the least significant bit of a byte.
 *
 *      Intel (little-endian): start = the LSB; following bits count UP through the frame.
 *          start 4, length 12, value 0xABC:   byte 0 = C0  (bits 4..7 = 0xC)   byte 1 = AB
 *
 *      Motorola (big-endian): start = the MSB; toward the LSB, go down within a byte and,
 *          after bit 0 of a byte, continue at bit 7 of the NEXT byte.
 *          start 3, length 12, value 0xABC:   byte 0 = 0A  (bits 3..0 = 0xA)   byte 1 = BC
 *
 *          byte:     0                         1
 *          bit:      7  6  5  4  3  2  1  0    7  6  5  4  3  2  1  0
 *          Motorola:             MSB ───────►  ──────────────────────► LSB
 *
 *     typedef struct {
 *         uint8_t start;   // DBC start bit, 0..63
 *         uint8_t length;  // 1..64
 *         bool big_endian; // true: Motorola
 *         bool is_signed;  // two's complement
 *     } can_signal_t;
 *
 *     // The raw value, sign-extended if is_signed.
 *     int64_t can_get(const uint8_t data[8], const can_signal_t *s);
 *
 *     // Store the low length bits of value; every other bit of data is left as it was.
 *     void can_set(uint8_t data[8], const can_signal_t *s, int64_t value);
 *
 * The physical value is then raw * factor + offset from the DBC (for example 0.1 km/h per bit).
 * Do that in the caller, in fixed point if the target has no FPU.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t start;
    uint8_t length;
    bool big_endian;
    bool is_signed;
} can_signal_t;

/* ===================== YOUR CODE ===================== */

int64_t can_get(const uint8_t data[8], const can_signal_t *s) {
    /* TODO: this only handles byte-aligned Intel signals of 8 bits */
    return data[s->start / 8u];
}

void can_set(uint8_t data[8], const can_signal_t *s, int64_t value) {
    /* TODO */
    data[s->start / 8u] = (uint8_t)value;
}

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

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static const uint8_t kFrame[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};

static void test_intel_signals(void) {
    const uint8_t d[8] = {0x34, 0x12, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(d, &(can_signal_t){0, 16, false, false}), 0x1234, __LINE__);
    const uint8_t n[8] = {0xC0, 0xAB, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(n, &(can_signal_t){4, 12, false, false}), 0xABC, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){13, 10, false, false}), 0x229, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){0, 64, false, false}),
             (uintmax_t)((int64_t)0xEFCDAB8967452301ull), __LINE__);
}

static void test_motorola_signals(void) {
    const uint8_t d[8] = {0x12, 0x34, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(d, &(can_signal_t){7, 16, true, false}), 0x1234, __LINE__);
    const uint8_t n[8] = {0x0A, 0xBC, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(n, &(can_signal_t){3, 12, true, false}), 0xABC, __LINE__);
    /* crosses bytes 1-2 */
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){13, 10, true, false}), 0x234, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){7, 64, true, false}), 0x0123456789ABCDEF,
             __LINE__);
}

static void test_signed_signals(void) {
    const uint8_t d[8] = {0, 0xFE, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(d, &(can_signal_t){8, 8, false, true}), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)can_get(d, &(can_signal_t){8, 8, false, false}), 254, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){60, 4, false, true}), (uintmax_t)(-2),
             __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){39, 12, true, true}), (uintmax_t)(-1894),
             __LINE__);
    /* 1-bit signed */
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){0, 1, false, true}), (uintmax_t)(-1),
             __LINE__);
}

static void test_set_writes_only_its_bits(void) {
    uint8_t d[8];
    memcpy(d, kFrame, 8);
    const can_signal_t moto = {13, 10, true, false};
    can_set(d, &moto, 0x15A);
    check_eq((uintmax_t)can_get(d, &moto), 0x15A, __LINE__);
    check_eq((uintmax_t)d[0], 0x01, __LINE__);
    /* bits 7..6 of byte 1 untouched */
    check_eq((uintmax_t)(d[1] & 0xC0), (uintmax_t)(0x23 & 0xC0), __LINE__);
    /* bits 3..0 of byte 2 untouched */
    check_eq((uintmax_t)(d[2] & 0x0F), (uintmax_t)(0x45 & 0x0F), __LINE__);
    check_mem(d + 3, kFrame + 3, 5, __LINE__);

    const can_signal_t intel = {4, 12, false, true};
    memcpy(d, kFrame, 8);
    can_set(d, &intel, -100);
    check_eq((uintmax_t)can_get(d, &intel), (uintmax_t)(-100), __LINE__);
    check_eq((uintmax_t)(d[0] & 0x0F), 0x01, __LINE__);
    check_mem(d + 2, kFrame + 2, 6, __LINE__);
}

static void test_round_trips(void) {
    uint8_t d[8] = {0};
    const can_signal_t sigs[] = {
        {0, 64, false, false}, {7, 64, true, false}, {33, 7, false, true}, {38, 19, true, true},
    };
    const int64_t vals[] = {(int64_t)0x8000000000000001ull, 0x7EDCBA9876543210, -64, -200000};
    for (unsigned i = 0; i < 4; i++) {
        memset(d, 0xA5, sizeof d);
        can_set(d, &sigs[i], vals[i]);
        check_eq((uintmax_t)can_get(d, &sigs[i]), (uintmax_t)vals[i], __LINE__);
    }
}

int main(void) {
    run("intel signals", test_intel_signals);
    run("motorola signals", test_motorola_signals);
    run("signed signals", test_signed_signals);
    run("set writes only its bits", test_set_writes_only_its_bits);
    run("round trips", test_round_trips);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Walk the signal one bit at a time from its MSB, so both orders share the code that moves
 *    bits: Intel's MSB is at start + length - 1 and the next position is pos - 1; Motorola's MSB
 *    is at start and the next position is pos % 8 == 0 ? pos + 15 : pos - 1.
 *
 * 2. Sign-extend a length-bit value: if bit length - 1 is set and length < 64, subtract 1 <<
 *    length (in int64_t, after the bits are assembled in uint64_t).
 */
