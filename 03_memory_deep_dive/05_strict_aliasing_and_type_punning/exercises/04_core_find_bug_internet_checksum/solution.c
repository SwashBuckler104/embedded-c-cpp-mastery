/*
 * Solution 04 - Find the bug: the Internet checksum that casts its buffer
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

uint16_t inet_checksum(const uint8_t *data, size_t len) {
    uint64_t sum = 0;
    size_t i = 0;
    for (; i + 1u < len; i += 2u) {
        sum += ((uint32_t)data[i] << 8) | data[i + 1u]; /* big-endian word from bytes */
    }
    if (i < len) {
        sum += (uint32_t)data[i] << 8; /* odd trailing byte = high half, low half 0 */
    }
    while ((sum >> 16) != 0u) {
        sum = (sum & 0xFFFFu) + (sum >> 16);
    }
    return (uint16_t)~sum;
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

static void test_rfc1071_example(void) {
    const uint8_t d[8] = {0x00, 0x01, 0xF2, 0x03, 0xF4, 0xF5, 0xF6, 0xF7};
    check_eq((uintmax_t)inet_checksum(d, 8), 0x220D, __LINE__);
}

static void test_ipv4_header_at_odd_offset(void) {
    /* A real IPv4 header with its checksum field zeroed. */
    const uint8_t hdr[20] = {0x45, 0x00, 0x00, 0x73, 0x00, 0x00, 0x40, 0x00, 0x40, 0x11,
                             0x00, 0x00, 0xC0, 0xA8, 0x00, 0x01, 0xC0, 0xA8, 0x00, 0xC7};
    _Alignas(4) uint8_t rx[32];
    memcpy(rx + 1, hdr, sizeof hdr); /* odd offset, as in a receive ring buffer */
    const uint16_t c = inet_checksum(rx + 1, sizeof hdr);
    check_eq((uintmax_t)c, 0xB861, __LINE__);
    rx[1 + 10] = (uint8_t)(c >> 8); /* store the field big-endian */
    rx[1 + 11] = (uint8_t)(c & 0xFFu);
    check_eq((uintmax_t)inet_checksum(rx + 1, sizeof hdr), 0, __LINE__); /* receiver verification */
}

static void test_odd_length(void) {
    const uint8_t d[3] = {0x12, 0x34, 0x56};
    /* 0x1234 + 0x5600 = 0x6834 -> ~ = 0x97CB */
    check_eq((uintmax_t)inet_checksum(d, 3), 0x97CB, __LINE__);
    check_eq((uintmax_t)inet_checksum(d, 0), 0xFFFF, __LINE__);
}

int main(void) {
    run("rfc1071 example", test_rfc1071_example);
    run("ipv4 header at odd offset", test_ipv4_header_at_odd_offset);
    run("odd length", test_odd_length);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
