/*
 * Solution 01 - Three checksums: sum, XOR and Fletcher-16
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

uint8_t checksum_sum8(const uint8_t *p, size_t n) {
    unsigned sum = 0;
    for (size_t i = 0; i < n; i++) {
        sum += p[i];
    }
    return (uint8_t)(0u - sum);
}

uint8_t checksum_xor8(const uint8_t *p, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= p[i];
    }
    return x;
}

uint16_t fletcher16(const uint8_t *p, size_t n) {
    unsigned a = 0, b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + p[i]) % 255u;
        b = (b + a) % 255u;
    }
    return (uint16_t)(b << 8 | a);
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

bool nmea_valid(const char *sentence) {
    if (sentence[0] != '$') {
        return false;
    }
    uint8_t x = 0;
    const char *c = sentence + 1;
    for (; *c != '\0' && *c != '*'; c++) {
        x ^= (uint8_t)*c;
    }
    if (*c != '*') {
        return false;
    }
    const int hi = hex_value(c[1]);
    const int lo = (hi < 0) ? -1 : hex_value(c[2]);
    return lo >= 0 && (unsigned)(hi << 4 | lo) == x;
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
