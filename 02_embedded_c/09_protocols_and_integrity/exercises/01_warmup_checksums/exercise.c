/*
 * Exercise 01 - warm-up (15 min) - Three checksums: sum, XOR and Fletcher-16
 *
 * Before CRCs, many protocols used cheaper checks, and plenty still do: NMEA sentences (XOR),
 * Intel HEX records (two's-complement sum), and Fletcher checksums in some binary protocols.
 *
 *     // Two's-complement 8-bit checksum: the byte that makes the sum of all data bytes plus the
 *     // checksum equal 0 modulo 256 (as in Intel HEX records).
 *     uint8_t checksum_sum8(const uint8_t *p, size_t n);
 *
 *     // XOR of all bytes (as in NMEA 0183 sentences).
 *     uint8_t checksum_xor8(const uint8_t *p, size_t n);
 *
 *     // Fletcher-16: two running sums modulo 255, a = sum of bytes, b = sum of the successive a
 *     // values; the result is (b << 8) | a. Fletcher-16 of "abcde" is 0xC8F0.
 *     uint16_t fletcher16(const uint8_t *p, size_t n);
 *
 *     // Validate an NMEA sentence: "$<body>*<two uppercase or lowercase hex digits>", where the
 *     // checksum is the XOR of the bytes of <body> (between '$' and '*'). Anything after the two
 *     // hex digits (such as "\r\n") is ignored.
 *     bool nmea_valid(const char *sentence);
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

/* ===================== YOUR CODE ===================== */

uint8_t checksum_sum8(const uint8_t *p, size_t n) {
    /* TODO */
    uint8_t s = 0;
    for (size_t i = 0; i < n; i++) {
        s = (uint8_t)(s + p[i]);
    }
    return s;
}

uint8_t checksum_xor8(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return 0;
}

uint16_t fletcher16(const uint8_t *p, size_t n) {
    /* TODO */
    (void)p;
    (void)n;
    return 0;
}

bool nmea_valid(const char *sentence) {
    /* TODO */
    return sentence[0] == '$';
}

/* ============ CHECKS (no need to edit below) ============ */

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

static const uint8_t *bytes(const char *s) { return (const uint8_t *)s; }

static void test_sum8_makes_the_total_zero(void) {
    /* Intel HEX record :0300300002337A1E -> data bytes 03 00 30 00 02 33 7A, checksum 1E */
    const uint8_t rec[] = {0x03, 0x00, 0x30, 0x00, 0x02, 0x33, 0x7A};
    check_eq((uintmax_t)checksum_sum8(rec, sizeof rec), 0x1Eu, __LINE__);
    check_eq((uintmax_t)checksum_sum8(rec, 0), 0u, __LINE__);
    const uint8_t one[] = {0x01};
    check_eq((uintmax_t)checksum_sum8(one, 1), 0xFFu, __LINE__);
}

static void test_xor8(void) {
    const uint8_t d[] = {0x0F, 0xF0, 0x55};
    check_eq((uintmax_t)checksum_xor8(d, sizeof d), 0xAAu, __LINE__);
    check_eq((uintmax_t)checksum_xor8(d, 0), 0u, __LINE__);
}

static void test_fletcher16_reference_values(void) {
    check_eq((uintmax_t)fletcher16(bytes("abcde"), 5), 0xC8F0u, __LINE__);
    check_eq((uintmax_t)fletcher16(bytes("abcdef"), 6), 0x2057u, __LINE__);
    check_eq((uintmax_t)fletcher16(bytes("abcdefgh"), 8), 0x0627u, __LINE__);
    check_eq((uintmax_t)fletcher16(bytes(""), 0), 0u, __LINE__);
}

static void test_fletcher_sees_order_sum_does_not(void) {
    const uint8_t a[] = {1, 2, 3};
    const uint8_t b[] = {3, 2, 1};
    check_eq((uintmax_t)checksum_sum8(a, 3), (uintmax_t)checksum_sum8(b, 3), __LINE__);
    check_eq((uintmax_t)checksum_xor8(a, 3), (uintmax_t)checksum_xor8(b, 3), __LINE__);
    check((uintmax_t)fletcher16(a, 3) != (uintmax_t)fletcher16(b, 3), __LINE__);
}

static void test_nmea_sentences(void) {
    check(nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47"),
          __LINE__);
    check(nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47\r\n"),
          __LINE__);
    check(nmea_valid("$A*41"), __LINE__);
    check(nmea_valid("$GPGLL,,,,,,V,N*64"), __LINE__);
    check(!nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*48"),
          __LINE__);
    check(!nmea_valid("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,"), __LINE__);
    check(!nmea_valid("GPGLL,,,,,,V,N*64"), __LINE__);
    check(!nmea_valid("$A*4"), __LINE__);
    check(!nmea_valid("$A*G1"), __LINE__);
}

int main(void) {
    run("sum8 makes the total zero", test_sum8_makes_the_total_zero);
    run("xor8", test_xor8);
    run("fletcher16 reference values", test_fletcher16_reference_values);
    run("fletcher sees order sum does not", test_fletcher_sees_order_sum_does_not);
    run("nmea sentences", test_nmea_sentences);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. checksum_sum8 is (uint8_t)(0u - sum): the negation in unsigned arithmetic.
 *
 * 2. Fletcher-16 reduces both sums modulo 255 after every byte, so neither can overflow 16 bits.
 *
 * 3. For NMEA, find the '$' at the start and the '*', XOR everything between them, then parse two
 *    hex digits and compare. A missing '*' or a non-hex digit makes the sentence invalid.
 */
