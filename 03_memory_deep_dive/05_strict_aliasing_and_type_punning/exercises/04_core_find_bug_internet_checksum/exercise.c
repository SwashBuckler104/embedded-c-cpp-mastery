/*
 * Exercise 04 - core (20 min) - Find the bug: the Internet checksum that casts its buffer
 *
 * The Internet checksum (RFC 1071: IPv4 headers, UDP, ICMP) is the ones'-complement of the
 * ones'-complement sum of the data as big-endian 16-bit words. An odd trailing byte is padded
 * with a zero low byte. The implementation in exercise.c is "fast" because it reads the buffer
 * through a uint16_t *. It has three problems:
 *
 * 1. it reads a uint8_t buffer through a uint16_t lvalue (a strict-aliasing violation),
 * 2. at odd buffer offsets that's a misaligned access (UBSan: load of misaligned address), and
 * 3. it sums host-order words and drops an odd final byte, so the value is wrong on this
 *    little-endian host.
 *
 *     // Returns the checksum as a numeric value: store it big-endian into the header field.
 *     uint16_t inet_checksum(const uint8_t *data, size_t len);
 *
 * RFC 1071's example: bytes 00 01 F2 03 F4 F5 F6 F7 sum to 0x2DDF0, which folds to 0xDDF2, so
 * the checksum is 0x220D.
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
#include <string.h>

/* ===================== YOUR CODE ===================== */

uint16_t inet_checksum(const uint8_t *data, size_t len) {
    const uint16_t *w = (const uint16_t *)(const void *)data; /* "fast": two bytes at a time */
    uint32_t sum = 0;
    for (size_t i = 0; i < len / 2u; i++) {
        sum += w[i];
    }
    while ((sum >> 16) != 0u) {
        sum = (sum & 0xFFFFu) + (sum >> 16);
    }
    return (uint16_t)~sum;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Build each word from two bytes: (uint32_t)data[i] << 8 | data[i + 1]. That handles alignment,
 *    aliasing and byte order in one go.
 *
 * 2. Accumulate into a uint32_t (or uint64_t for long buffers) and fold the carries at the end:
 *    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);.
 *
 * 3. Odd length: the last byte is the high half of a final word: sum += (uint32_t)data[len - 1] <<
 *    8.
 *
 * FOLLOW-UP QUESTIONS
 *   - Verifying a received header: summing it including its checksum field gives 0xFFFF, so the
 *     checksum of the whole header is 0. Why?
 *   - How do production stacks make this fast without UB? (memcpy loads of 4 or 8 bytes, deferred
 *     byte swap, adding with carry. Ones'-complement addition is byte-order independent up to a
 *     final swap.)
 */
