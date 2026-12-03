/*
 * Solution 01 - Predict the output: Q-format values
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *    1: 8192
 *    2: -640
 *    3: 65
 *    4: 750
 *    5: 8192
 *    6: 1500
 *    7: 999969
 *    8: 65536
 *    9: 16768
 *   10: 65500
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    /* Q15 of 0.25 */
    printf(" 1: %d\n", (int)(int16_t)(0.25 * 32768));  /* 0.25 * 2^15 */
    /* Q8.8 of -2.5 */
    printf(" 2: %d\n", (int)(int16_t)(-2.5 * 256));  /* -2.5 * 2^8 */
    /* Q16.16 of 0.001 (the cast truncates) */
    printf(" 3: %d\n", (int)(int32_t)(0.001 * 65536));  /* 65.536, truncated */
    /* Q15 raw 24576, in thousandths */
    printf(" 4: %d\n", 24576 * 1000 / 32768);  /* 0.75 */
    /* Q15 0.5 * 0.5 */
    printf(" 5: %d\n", (16384 * 16384) >> 15);  /* 0.25 in Q15 */
    /* Q8.8 raw 0x0180, in thousandths */
    printf(" 6: %d\n", 0x0180 * 1000 / 256);  /* 384 / 256 = 1.5 */
    /* the largest Q15 value, in millionths */
    printf(" 7: %d\n", (int)(32767 * 1000000LL / 32768));  /* 0.999969...: Q15 can't reach 1.0 */
    /* Q16.16 1.0 * 1.0 */
    printf(" 8: %d\n", (int)(((long long)65536 * 65536) >> 16));  /* 1.0 in Q16.16 */
    /* Q8.8 1.5 plus Q15 0.5, added raw (a bug) */
    printf(" 9: %d\n", 384 + 16384);  /* a meaningless sum */
    /* ...and line 9's result read as Q8.8, in thousandths */
    printf("10: %d\n", 16768 * 1000 / 256);  /* 65.5 instead of 2.0 */
    return 0;
}
