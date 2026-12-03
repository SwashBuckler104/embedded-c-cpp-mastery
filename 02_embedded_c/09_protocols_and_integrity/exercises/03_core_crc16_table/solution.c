/*
 * Solution 03 - A table-driven, streaming CRC-16
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CRC16_INIT 0xFFFFu

/* ===================== SOLUTION ===================== */

#define POLY 0x1021u

uint16_t crc16_bitwise(const uint8_t *p, size_t n) {
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)(p[i] << 8);
        for (int b = 0; b < 8; b++) {
            const unsigned shifted = (unsigned)crc << 1;
            crc = (uint16_t)((crc & 0x8000u) ? shifted ^ POLY : shifted);
        }
    }
    return crc;
}

void crc16_table_build(uint16_t table[256]) {
    for (unsigned i = 0; i < 256u; i++) {
        uint16_t c = (uint16_t)(i << 8);
        for (int b = 0; b < 8; b++) {
            c = (uint16_t)((c & 0x8000u) ? (((unsigned)c << 1) ^ POLY) : ((unsigned)c << 1));
        }
        table[i] = c;
    }
}

uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        crc = (uint16_t)((crc << 8) ^ table[(crc >> 8) ^ p[i]]);
    }
    return crc;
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
