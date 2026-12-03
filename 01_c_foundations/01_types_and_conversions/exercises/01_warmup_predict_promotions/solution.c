/*
 * Solution 01 - Predict the output: integer promotion
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output on a 64-bit Linux PC:
 *    1: 300
 *    2: 44
 *    3: 4
 *    4: -16
 *    5: 240
 *    6: 65536
 *    7: 0
 *    8: 4294967295
 *    9: 255
 *   10: 4
 *   11: 198
 *   12: -3
 *   13: -1
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint8_t a = 200, b = 100;
    uint8_t m = 0x0F;
    uint16_t s = 0xFFFF;
    int8_t neg = -1;

    printf(" 1: %d\n", a + b);             /* both promote to int first: no wrap */
    printf(" 2: %d\n", (uint8_t)(a + b));  /* the cast cuts 300 to 8 bits: 300 - 256 */
    printf(" 3: %zu\n", sizeof(a + b));    /* the type of a + b is int */
    printf(" 4: %d\n", ~m);                /* m becomes int 0x0000000F, ~ gives 0xFFFFFFF0 */
    printf(" 5: %d\n", (uint8_t)~m);       /* cast back to 8 bits: 0xF0 */
    printf(" 6: %d\n", s + 1);             /* 65535 + 1 computed in int */
    printf(" 7: %d\n", (uint16_t)(s + 1)); /* 65536 cut to 16 bits */
    printf(" 8: %u\n", (unsigned)neg);     /* -1 converted to unsigned int: all ones */
    printf(" 9: %d\n", (uint8_t)neg);      /* -1 converted to uint8_t: 0xFF */
    printf("10: %zu\n", sizeof('a'));      /* a character constant has type int in C */
    printf("11: %d\n", a / 3 * 3);         /* 200 / 3 truncates to 66, then 66 * 3 */
    printf("12: %d\n", -7 / 2);            /* division truncates toward zero */
    printf("13: %d\n", -7 % 2);            /* the remainder has the sign of the dividend */
    return 0;
}
