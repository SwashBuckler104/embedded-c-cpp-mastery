/*
 * Exercise 08 - interview (30-40 min) - Decode CAN signals in Intel and Motorola byte order
 *
 * A CAN database (DBC file) describes each signal in an 8-byte frame by start bit, length and
 * byte order. Bits are numbered LSB-first within each byte: bit 0 is the LSB of byte 0, bit 7
 * its MSB, bit 8 the LSB of byte 1, and so on.
 *
 * - Intel (little-endian): start_bit is the signal's LSB. The signal continues to higher bit
 *   numbers, so it's simply the frame read as a little-endian 64-bit integer, shifted right by
 *   start_bit.
 * - Motorola (big-endian), DBC convention: start_bit is the signal's MSB. The signal continues
 *   to lower bit numbers within that byte. After bit 0 of a byte it continues at bit 7 of the
 *   next byte (bit number + 15).
 *
 *     Motorola, start_bit = 3, length = 8:
 *      byte 0: 7 6 5 4 [3 2 1 0]     -> signal bits 7..4 (MSB first)
 *      byte 1:[7 6 5 4] 3 2 1 0      -> signal bits 3..0
 *
 *     // length 1..64; the signal lies entirely within data[0..7].
 *     uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length);
 *     uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length);
 *     // Interpret the low length bits of raw as two's complement.
 *     int64_t  can_to_signed(uint64_t raw, unsigned length);
 *
 * RULES
 *   - No reading past data[7]. length == 64 must work (careful with 1ull << 64).
 *   - can_to_signed without implementation-defined conversions.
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

uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length) {
    (void)data;
    (void)start_bit;
    (void)length;
    return 0; /* TODO */
}

uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length) {
    (void)data;
    (void)start_bit;
    (void)length;
    return 0; /* TODO */
}

int64_t can_to_signed(uint64_t raw, unsigned length) {
    (void)raw;
    (void)length;
    return 0; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Intel: assemble uint64_t frame from the 8 bytes little-endian, then shift and mask. The mask
 *    for length == 64 is all ones.
 *
 * 2. Motorola, bit by bit: pos = start_bit. For each of length bits, append bit pos to the result,
 *    then step: if pos % 8 == 0, pos += 15, otherwise pos -= 1.
 *
 * 3. can_to_signed: with m = 1ull << (length - 1), if the sign bit is clear return the value,
 *    otherwise return -(int64_t)(~raw & mask) - 1. Each step stays in range.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why do DBC tools disagree on what "start bit" means for Motorola signals?
 *   - Apply scale and offset: physical = raw * factor + offset. What changes in fixed point?
 */
