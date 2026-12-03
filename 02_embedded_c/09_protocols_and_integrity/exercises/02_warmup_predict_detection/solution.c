/*
 * Solution 02 - Predict the output: which check catches which error?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output (sum8, xor8, Fletcher-16, CRC-16; 1 = error detected):
 *   1: 0 0 1 1
 *   2: 1 1 1 1
 *   3: 0 0 1 1
 *   4: 0 0 0 1
 *   5: 1 1 0 1
 *
 * Only the CRC catches all five. That is why links and flash images use a
 * CRC: the simple checksums miss whole classes of common errors.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t sum8(const uint8_t *p, size_t n) {
    unsigned s = 0;
    for (size_t i = 0; i < n; i++) {
        s += p[i];
    }
    return (uint8_t)(0u - s);
}

static uint8_t xor8(const uint8_t *p, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= p[i];
    }
    return x;
}

static uint16_t fletcher16(const uint8_t *p, size_t n) {
    unsigned a = 0, b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + p[i]) % 255u;
        b = (b + a) % 255u;
    }
    return (uint16_t)(b << 8 | a);
}

static uint16_t crc16(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)(p[i] << 8);
        for (int b = 0; b < 8; b++) {
            crc = (uint16_t)((crc & 0x8000u) ? ((unsigned)crc << 1) ^ 0x1021u : (unsigned)crc << 1);
        }
    }
    return crc;
}

static const uint8_t sent[] = {0x10, 0x00, 0x30, 0x40};

static void report(int n, const uint8_t *e, size_t len) {
    printf("%d: %d %d %d %d\n", n, sum8(e, len) != sum8(sent, 4), xor8(e, len) != xor8(sent, 4),
           fletcher16(e, len) != fletcher16(sent, 4), crc16(e, len) != crc16(sent, 4));
}

int main(void) {
    const uint8_t swapped[] = {0x30, 0x00, 0x10, 0x40};       /* bytes 0 and 2 swapped */
    const uint8_t one_bit[] = {0x18, 0x00, 0x30, 0x40};       /* bit 3 of byte 0 flipped */
    const uint8_t two_bits[] = {0x90, 0x00, 0xB0, 0x40};      /* bit 7 flipped in bytes 0 and 2 */
    const uint8_t inserted[] = {0x00, 0x10, 0x00, 0x30, 0x40}; /* a 0x00 byte inserted first */
    const uint8_t ff[] = {0x10, 0xFF, 0x30, 0x40};            /* byte 1: 0x00 became 0xFF */

    /* sum and XOR ignore byte order; Fletcher and the CRC don't */
    report(1, swapped, sizeof swapped);
    /* every check catches a single flipped bit */
    report(2, one_bit, sizeof one_bit);
    /* XOR: the two flips cancel; sum: +128 +128 = 256 = 0 */
    report(3, two_bits, sizeof two_bits);
    /* a leading 0x00 changes neither sum, nor XOR, nor Fletcher */
    report(4, inserted, sizeof inserted);
    /* Fletcher works modulo 255, where 0xFF equals 0x00 */
    report(5, ff, sizeof ff);
    return 0;
}
