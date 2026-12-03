/*
 * Solution 07 - Predict the output: one word, three views
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output on a little-endian machine:
 *   1: 0x78
 *   2: 0x12
 *   3: 0x5678
 *   4: 0x1234
 *   5: 0x123456FF
 *   6: 2
 *   7: 0xFF563412
 *
 * In memory, 0x12345678 is stored as 78 56 34 12 (lowest address first).
 * On a big-endian machine it would be 12 34 56 78, and lines 1-6 change.
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    union {
        uint32_t word;
        uint16_t halves[2];
        uint8_t bytes[4];
    } u;

    u.word = 0x12345678u;
    printf("1: 0x%02X\n", u.bytes[0]);  /* memory holds 78 56 34 12: byte 0 is the LSB */
    printf("2: 0x%02X\n", u.bytes[3]);  /* byte 3 is the MSB */
    printf("3: 0x%04X\n", u.halves[0]);  /* bytes 0-1: 78 56 -> 0x5678 */
    printf("4: 0x%04X\n", u.halves[1]);  /* bytes 2-3: 34 12 -> 0x1234 */
    u.bytes[0] = 0xFF;
    printf("5: 0x%08X\n", (unsigned)u.word);  /* the lowest byte became FF */
    uint16_t h = 0x0102;
    printf("6: %u\n", (unsigned)*(const uint8_t *)&h);  /* the low byte of 0x0102 comes first */
    printf("7: 0x%08X\n", (unsigned)__builtin_bswap32(u.word));  /* bytes reversed */
    return 0;
}
