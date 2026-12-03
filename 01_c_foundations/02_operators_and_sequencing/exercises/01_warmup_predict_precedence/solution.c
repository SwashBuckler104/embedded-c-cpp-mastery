/*
 * Solution 01 - Predict the output: operator precedence
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 *   Expected warning: -Wparentheses
 *
 * Output:
 *    1: 0
 *    2: 1
 *    3: 8
 *    4: 100
 *    5: 3
 *    6: 1
 *    7: 1
 *    8: 1
 *    9: 15
 *   10: 22
 *   11: 3
 *   12: -8
 *   13: 0
 *
 * The lesson: when an expression mixes &, |, <<, == or ?:, add parentheses.
 * They cost nothing and say what you mean.
 */
#include <stdio.h>

int main(void) {
    unsigned s = 0x06, a = 3, b = 5;
    int i = 10;

    printf(" 1: %u\n", s & 0x04 == 0x04);     /* s & (0x04 == 0x04) = 6 & 1 */
    printf(" 2: %u\n", (s & 0x04) == 0x04);   /* 4 == 4 */
    printf(" 3: %u\n", 1u << 2 + 1);          /* 1 << (2 + 1) */
    printf(" 4: %u\n", a + b ? 100u : 200u);  /* (a + b) ? ...: 8 counts as true */
    printf(" 5: %d\n", 1 + 2 * 3 % 4);        /* 1 + ((2 * 3) % 4) = 1 + 2 */
    printf(" 6: %d\n", !i + 1);               /* (!10) + 1 = 0 + 1 */
    printf(" 7: %d\n", !!i);                  /* !! turns any non-zero value into 1 */
    printf(" 8: %d\n", a < b == 1);           /* (3 < 5) == 1 */
    printf(" 9: %u\n", ~0u >> 28);            /* 0xFFFFFFFF >> 28 = 0xF */
    printf("10: %d\n", (i++, i * 2));         /* i becomes 11, then 11 * 2 */
    printf("11: %u\n", a | b & 1u);           /* a | (b & 1) = 3 | 1 */
    printf("12: %d\n", -i / 4 * 4);           /* (-11 / 4) * 4 = -2 * 4: truncates toward 0 */
    printf("13: %d\n", 7 > 3 > 1);            /* (7 > 3) > 1 is 1 > 1 */
    return 0;
}
