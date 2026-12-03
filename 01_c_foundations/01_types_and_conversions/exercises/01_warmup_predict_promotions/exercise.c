/*
 * Exercise 01 - warm-up (5-10 min) - Predict the output: integer promotion
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down the number each
 *   line will print (fill in the "guess:" comments). Then build, run, and
 *   compare. For every line you got wrong, work out why before moving on.
 *
 *   Assume a 64-bit Linux PC with GCC or Clang: int is 32 bits, long is 64 bits.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint8_t a = 200, b = 100;
    uint8_t m = 0x0F;
    uint16_t s = 0xFFFF;
    int8_t neg = -1;

    printf(" 1: %d\n", a + b);             /* guess: */
    printf(" 2: %d\n", (uint8_t)(a + b));  /* guess: */
    printf(" 3: %zu\n", sizeof(a + b));    /* guess: */
    printf(" 4: %d\n", ~m);                /* guess: */
    printf(" 5: %d\n", (uint8_t)~m);       /* guess: */
    printf(" 6: %d\n", s + 1);             /* guess: */
    printf(" 7: %d\n", (uint16_t)(s + 1)); /* guess: */
    printf(" 8: %u\n", (unsigned)neg);     /* guess: */
    printf(" 9: %d\n", (uint8_t)neg);      /* guess: */
    printf("10: %zu\n", sizeof('a'));      /* guess: */
    printf("11: %d\n", a / 3 * 3);         /* guess: */
    printf("12: %d\n", -7 / 2);            /* guess: */
    printf("13: %d\n", -7 % 2);            /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Every operand narrower than int becomes an int before the operator runs.
 *    Results are only cut down when they are cast or stored into a narrower type.
 *
 * 2. Converting to an unsigned type is "value modulo 2^N". -1 becomes all ones
 *    in that width.
 *
 * 3. Since C99, integer division truncates toward zero, and a % b has the sign
 *    of a, so that (a / b) * b + a % b == a.
 */
