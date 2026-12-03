/*
 * Exercise 02 - warm-up (10-15 min) - Predict the output: which check catches which error?
 *
 * A 4-byte message 10 00 30 40 is protected four ways: the 8-bit
 * two's-complement sum, the 8-bit XOR, Fletcher-16 (both from exercise 01),
 * and CRC-16/CCITT-FALSE (examples/crc_variants.c). Five corrupted copies
 * arrive. For each one, report() prints 1 if a check's value differs from the
 * original's (the error is detected) and 0 if not, in the order
 * sum8, xor8, Fletcher-16, CRC-16.
 *
 * TASK
 *   Do NOT run this program yet. Write the four digits each report() line will
 *   print in its "guess:" comment, like 1 0 1 1. Then build, run, and compare.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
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

    report(1, swapped, sizeof swapped);    /* guess: */
    report(2, one_bit, sizeof one_bit);    /* guess: */
    report(3, two_bits, sizeof two_bits);  /* guess: */
    report(4, inserted, sizeof inserted);  /* guess: */
    report(5, ff, sizeof ff);              /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Sum and XOR don't depend on the order of the bytes. Flipping the same bit
 *    in two bytes cancels out in XOR, and flipping bit 7 twice adds 256 to the
 *    sum, which is 0 modulo 256.
 *
 * 2. Fletcher works modulo 255: a byte 0x00 and a byte 0xFF are the same value
 *    to it. A leading zero byte adds 0 to both of its sums.
 *
 * 3. A CRC with a non-zero initial value does see leading zeros, and it
 *    catches every error this short.
 */
