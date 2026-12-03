/*
 * Exercise 09 - interview (10 min) - Predict the output: signed meets unsigned
 *
 * TASK
 *   The classic interview snippets. Do NOT run this program yet. Read main()
 *   and write down what each line will print (fill in the "guess:" comments).
 *   Then build, run, and compare.
 *
 *   Assume a 64-bit Linux PC: int is 32 bits, long and size_t are 64 bits.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Expected warning: -Wsign-compare
 *   Expected warning: -Wsign-conversion (only if you add -Wsign-conversion)
 *   The compiler warns about some of these lines. That is the lesson: with
 *   -Werror, code like this never reaches a code review. (The warnings are
 *   also a big clue, so make your guesses before you build.)
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    unsigned int a = 6;
    int b = -20;
    printf("1: %s\n", a + b > 6 ? ">6" : "<=6"); /* guess: */

    int i = -1;
    unsigned int u = 1;
    printf("2: %s\n", i < u ? "less" : "not less"); /* guess: */

    int8_t s8 = -1;
    uint8_t u8 = 255;
    printf("3: %s\n", s8 == u8 ? "equal" : "different"); /* guess: */

    int32_t x = -1;
    uint32_t y = 0xFFFFFFFF;
    printf("4: %s\n", x == y ? "equal" : "different"); /* guess: */

    long l = -1;
    printf("5: %s\n", l < 1u ? "less" : "not less"); /* guess: */

    uint16_t us = 0;
    printf("6: %s\n", us - 1 > 0 ? "positive" : "not positive"); /* guess: */

    size_t len = 0;
    printf("7: %s\n", len - 1 > 0 ? "positive" : "not positive"); /* guess: */

    printf("8: %s\n", strlen("ab") - strlen("abc") > 0 ? "longer" : "shorter"); /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. First promote (int8_t, uint8_t, uint16_t become int). Then, for mixed
 *    operands, the usual arithmetic conversions decide: same rank means
 *    unsigned wins; a wider signed type that can hold every unsigned value wins.
 *
 * 2. size_t is unsigned long, wider than int, so len - 1 stays unsigned and
 *    wraps. uint16_t is narrower than int, so us - 1 is a negative int.
 *
 * 3. The safe way to compare string lengths is strlen(s) > strlen(t), never by
 *    subtracting.
 */
