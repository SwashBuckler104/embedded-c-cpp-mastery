/*
 * Exercise 01 - warm-up (10 min) - Predict the output: Q-format values
 *
 * TASK
 *   Do NOT run this program yet. Work out the integer each line prints and
 *   write it in the "guess:" comment. Then build, run, and compare.
 *
 *   Q15 is int16_t with 15 fraction bits (value = raw / 32768), Q8.8 is
 *   int16_t with 8 fraction bits, and Q16.16 is int32_t with 16.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    /* Q15 of 0.25 */
    printf(" 1: %d\n", (int)(int16_t)(0.25 * 32768));                /* guess: */
    /* Q8.8 of -2.5 */
    printf(" 2: %d\n", (int)(int16_t)(-2.5 * 256));                  /* guess: */
    /* Q16.16 of 0.001 (the cast truncates) */
    printf(" 3: %d\n", (int)(int32_t)(0.001 * 65536));               /* guess: */
    /* Q15 raw 24576, in thousandths */
    printf(" 4: %d\n", 24576 * 1000 / 32768);                        /* guess: */
    /* Q15 0.5 * 0.5 */
    printf(" 5: %d\n", (16384 * 16384) >> 15);                       /* guess: */
    /* Q8.8 raw 0x0180, in thousandths */
    printf(" 6: %d\n", 0x0180 * 1000 / 256);                         /* guess: */
    /* the largest Q15 value, in millionths */
    printf(" 7: %d\n", (int)(32767 * 1000000LL / 32768));            /* guess: */
    /* Q16.16 1.0 * 1.0 */
    printf(" 8: %d\n", (int)(((long long)65536 * 65536) >> 16));     /* guess: */
    /* Q8.8 1.5 plus Q15 0.5, added raw (a bug) */
    printf(" 9: %d\n", 384 + 16384);                                 /* guess: */
    /* ...and line 9's result read as Q8.8, in thousandths */
    printf("10: %d\n", 16768 * 1000 / 256);                          /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Encoding: raw = value * 2^f. Decoding: value = raw / 2^f.
 *
 * 2. 0.001 * 65536 = 65.536, and a cast to an integer type truncates toward
 *    zero.
 *
 * 3. Line 9 adds numbers in two different formats. The result means nothing
 *    in either, which is why fixed-point code keeps the format in the type or
 *    the name (speed_q8, gain_q15).
 */
