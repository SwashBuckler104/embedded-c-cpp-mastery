/*
 * Exercise 07 - interview (10 min) - Predict the output: one word, three views
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down what each line
 *   will print (fill in the "guess:" comments). Then build, run, and compare.
 *
 *   Assume a little-endian PC (x86-64 and Arm are both little-endian). Reading
 *   a union member other than the one last written is defined in C: the bytes
 *   are reinterpreted. (It is not defined in C++.)
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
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
    printf("1: 0x%02X\n", u.bytes[0]);                           /* guess: */
    printf("2: 0x%02X\n", u.bytes[3]);                           /* guess: */
    printf("3: 0x%04X\n", u.halves[0]);                          /* guess: */
    printf("4: 0x%04X\n", u.halves[1]);                          /* guess: */
    u.bytes[0] = 0xFF;
    printf("5: 0x%08X\n", (unsigned)u.word);                     /* guess: */
    uint16_t h = 0x0102;
    printf("6: %u\n", (unsigned)*(const uint8_t *)&h);           /* guess: */
    printf("7: 0x%08X\n", (unsigned)__builtin_bswap32(u.word));  /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Write out the four bytes of 0x12345678 in address order for a
 *    little-endian machine first.
 *
 * 2. halves[0] is made of bytes 0 and 1, read as a little-endian 16-bit value.
 *
 * 3. After line 5 the word's lowest-addressed byte, its least significant
 *    one, is 0xFF.
 *
 * FOLLOW-UP QUESTIONS
 *   - Which lines change on a big-endian machine, and to what?
 *   - Why is the same union trick undefined behaviour in C++, and what replaces it?
 *     (memcpy or std::bit_cast.)
 */
