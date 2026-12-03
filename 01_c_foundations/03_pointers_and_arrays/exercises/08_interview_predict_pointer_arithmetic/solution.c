/*
 * Solution 08 - Predict the output: pointer arithmetic and bytes
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g solution.c -o solution && ./solution
 *
 * Output on a little-endian 64-bit PC:
 *   1: 4
 *   2: 16
 *   3: 1
 *   4: 0x44
 *   5: 0x77
 *   6: 0x99AABBCC
 *   7: 2
 *   8: 8
 *   9: 0xDD
 *
 * How w sits in memory (little-endian: lowest byte first):
 *
 *   byte:  0  1  2  3   4  5  6  7   8  9  10 11  12 13 14 15
 *         44 33 22 11  88 77 66 55  CC BB AA 99  00 FF EE DD
 *         \__ w[0] _/  \__ w[1] _/  \__ w[2] _/  \__ w[3] _/
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint32_t w[4] = {0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00};
    uint8_t *b = (uint8_t *)w; /* a byte pointer may look at the bytes of any object */
    uint32_t *p = w;
    uint32_t (*pa)[4] = &w;

    printf("1: %u\n", (unsigned)((uintptr_t)(p + 1) - (uintptr_t)p));   /* 4: one uint32_t         */
    printf("2: %u\n", (unsigned)((uintptr_t)(pa + 1) - (uintptr_t)pa)); /* 16: one whole uint32_t[4] */
    printf("3: %u\n", (unsigned)((uintptr_t)(b + 1) - (uintptr_t)b));   /* 1: one byte             */
    printf("4: 0x%02X\n", (unsigned)b[0]);                              /* 0x44: byte 0 (table)    */
    printf("5: 0x%02X\n", (unsigned)b[5]);                              /* 0x77: byte 5 (table)    */
    printf("6: 0x%08X\n", (unsigned)*(p + 2));                          /* 0x99AABBCC: just w[2]   */
    printf("7: %d\n", (int)(&w[3] - &w[1]));                            /* 2: two uint32_t apart   */
    printf("8: %d\n", (int)((uint8_t *)&w[3] - (uint8_t *)&w[1]));      /* 8: eight bytes apart    */
    printf("9: 0x%02X\n", (unsigned)*(b + sizeof w - 1));               /* 0xDD: byte 15 (table)   */
    return 0;
}
