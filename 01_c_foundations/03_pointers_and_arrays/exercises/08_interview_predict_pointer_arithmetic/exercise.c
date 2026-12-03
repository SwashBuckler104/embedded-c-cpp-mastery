/*
 * Exercise 08 - interview (10 min) - Predict the output: pointer arithmetic and bytes
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down what each line
 *   will print (fill in the "guess:" comments). Then build, run, and compare.
 *   For every line you got wrong, work out why before moving on.
 *
 *   Assume a little-endian 64-bit PC (x86-64, or ARM64 in its normal mode).
 *   Little-endian means the LOWEST byte of a number is stored first.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint32_t w[4] = {0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00};
    uint8_t *b = (uint8_t *)w; /* a byte pointer may look at the bytes of any object */
    uint32_t *p = w;
    uint32_t (*pa)[4] = &w;

    printf("1: %u\n", (unsigned)((uintptr_t)(p + 1) - (uintptr_t)p));   /* guess: */
    printf("2: %u\n", (unsigned)((uintptr_t)(pa + 1) - (uintptr_t)pa)); /* guess: */
    printf("3: %u\n", (unsigned)((uintptr_t)(b + 1) - (uintptr_t)b));   /* guess: */
    printf("4: 0x%02X\n", (unsigned)b[0]);                              /* guess: */
    printf("5: 0x%02X\n", (unsigned)b[5]);                              /* guess: */
    printf("6: 0x%08X\n", (unsigned)*(p + 2));                          /* guess: */
    printf("7: %d\n", (int)(&w[3] - &w[1]));                            /* guess: */
    printf("8: %d\n", (int)((uint8_t *)&w[3] - (uint8_t *)&w[1]));      /* guess: */
    printf("9: 0x%02X\n", (unsigned)*(b + sizeof w - 1));               /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. pointer + 1 moves by the size of the type it points to.
 *    What type does pa point to?
 *
 * 2. Little-endian: 0x11223344 is stored in memory as 44 33 22 11.
 *
 * 3. Subtracting two pointers counts ELEMENTS of the pointer's type, not bytes.
 *
 * FOLLOW-UP QUESTIONS
 *   - Which lines would change on a big-endian machine?
 *   - Is *(uint32_t *)(b + 1) allowed? (No: the address is misaligned, and on
 *     a Cortex-M0 it causes a hard fault.)
 */
