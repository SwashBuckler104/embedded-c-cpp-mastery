/*
 * Exercise 03 - core (30 min) - A table-driven, streaming CRC-16
 *
 * The bitwise CRC loop costs 8 iterations per byte. A 256-entry table, the CRC of each possible
 * leading byte, turns that into one lookup per byte, which matters at megabit link rates. Real
 * receivers also see data in pieces (DMA blocks, UART bursts), so the CRC must be computable
 * incrementally.
 *
 * CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF, MSB-first (not reflected), no
 * final XOR. Check value: "123456789" gives 0x29B1.
 *
 *     #define CRC16_INIT 0xFFFFu
 *
 *     // Reference: one bit at a time.
 *     uint16_t crc16_bitwise(const uint8_t *p, size_t n);
 *
 *     // table[i] = the CRC register after shifting the byte i through it, starting from 0
 *     void crc16_table_build(uint16_t table[256]);
 *
 *     // Continue a CRC over n more bytes. Start with CRC16_INIT; the CRC of a message is the same
 *     // however it is split into calls.
 *     uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n);
 *
 * Expected complexity: crc16_update is O(n) with one table lookup per byte; the table costs 512
 * bytes (put it in flash as a const array on a real target, generated once by this function or
 * a script).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CRC16_INIT 0xFFFFu

/* ===================== YOUR CODE ===================== */

uint16_t crc16_bitwise(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return CRC16_INIT;
}

void crc16_table_build(uint16_t table[256]) {
    /* TODO */
    for (unsigned i = 0; i < 256u; i++) {
        table[i] = 0;
    }
}

uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n) {
    /* TODO */
    (void)table;
    (void)p;
    (void)n;
    return crc;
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

static const uint8_t kCheck[] = "123456789";

static void test_bitwise_check_value(void) {
    check_eq((uintmax_t)crc16_bitwise(kCheck, 9), 0x29B1u, __LINE__);
    check_eq((uintmax_t)crc16_bitwise(kCheck, 0), 0xFFFFu, __LINE__);
}

static void test_table_entries(void) {
    uint16_t t[256];
    crc16_table_build(t);
    check_eq((uintmax_t)t[0], 0x0000u, __LINE__);
    /* one bit at the bottom of the byte: the polynomial itself */
    check_eq((uintmax_t)t[1], 0x1021u, __LINE__);
    check_eq((uintmax_t)t[0x80], 0x9188u, __LINE__);
    check_eq((uintmax_t)t[0xFF], 0x1EF0u, __LINE__);
}

static void test_table_matches_bitwise(void) {
    uint16_t t[256];
    crc16_table_build(t);
    check_eq((uintmax_t)crc16_update(t, CRC16_INIT, kCheck, 9), 0x29B1u, __LINE__);
    uint8_t buf[300];
    uint32_t x = 12345u;
    for (unsigned i = 0; i < sizeof buf; i++) {
        x = x * 1103515245u + 12345u;
        buf[i] = (uint8_t)(x >> 16);
    }
    for (size_t n = 0; n <= sizeof buf; n += 37) {
        check_eq((uintmax_t)crc16_update(t, CRC16_INIT, buf, n), (uintmax_t)crc16_bitwise(buf, n),
                 __LINE__);
    }
}

static void test_streaming_in_pieces(void) {
    uint16_t t[256];
    crc16_table_build(t);
    for (size_t split = 0; split <= 9; split++) {
        uint16_t crc = crc16_update(t, CRC16_INIT, kCheck, split);
        crc = crc16_update(t, crc, kCheck + split, 9 - split);
        check_eq((uintmax_t)crc, 0x29B1u, __LINE__);
    }
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0; i < 9; i++) {
        crc = crc16_update(t, crc, &kCheck[i], 1);
    }
    check_eq((uintmax_t)crc, 0x29B1u, __LINE__);
}

int main(void) {
    run("bitwise check value", test_bitwise_check_value);
    run("table entries", test_table_entries);
    run("table matches bitwise", test_table_matches_bitwise);
    run("streaming in pieces", test_streaming_in_pieces);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A table entry is the bitwise algorithm run on a single byte with the register starting at 0:
 *    c = i << 8, then 8 rounds of "shift left, XOR the polynomial if the top bit was set".
 *
 * 2. The byte update: crc = (crc << 8) ^ table[(crc >> 8) ^ byte], truncated to 16 bits.
 */
