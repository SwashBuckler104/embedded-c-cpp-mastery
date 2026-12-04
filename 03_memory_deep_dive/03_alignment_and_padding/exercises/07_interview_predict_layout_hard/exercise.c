/*
 * Exercise 07 - interview (10 min) - Predict the output: unions, flexible arrays, _Alignas
 *
 * TASK
 *   Do NOT run this program yet. Read the types and write down the number
 *   each line of main() will print (fill in the "guess:" comments). Then
 *   build, run, and compare. For every line you got wrong, work out why.
 *
 *   Assume x86-64 Linux (System V ABI).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with the layout of each type.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct S1 { uint8_t a; uint64_t b; uint8_t c; };
struct S2 { uint8_t a; uint8_t c; uint64_t b; };
union  U  { uint8_t bytes[5]; uint32_t word; };
/* data[] is a flexible array member */
struct S3 { uint16_t len; uint8_t data[]; };
struct S4 { uint8_t tag; _Alignas(16) uint8_t blob[4]; };
struct S5 { struct S2 inner[2]; uint8_t z; };

int main(void) {
    printf("1: %zu\n", sizeof(struct S1));         /* guess: */
    printf("2: %zu\n", sizeof(struct S2));         /* guess: */
    printf("3: %zu\n", sizeof(union U));           /* guess: */
    printf("4: %zu\n", _Alignof(union U));         /* guess: */
    printf("5: %zu\n", sizeof(struct S3));         /* guess: */
    printf("6: %zu\n", offsetof(struct S4, blob)); /* guess: */
    printf("7: %zu\n", sizeof(struct S4));         /* guess: */
    printf("8: %zu\n", sizeof(struct S5));         /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A union is as large as its largest member, rounded up to its strictest
 *    alignment.
 *
 * 2. A flexible array member adds nothing to sizeof. You allocate
 *    sizeof(struct S3) + n bytes.
 *
 * 3. _Alignas(16) on a member raises the whole struct's alignment to 16, so
 *    the tail padding grows too.
 *
 * FOLLOW-UP QUESTIONS
 *
 * - Why must sizeof(struct S1) be a multiple of 8, even though nothing
 *   follows c inside the struct? (Think of an array of S1.)
 * - How many bytes do you malloc for an S3 holding 10 data bytes?
 * - Where in firmware would you put _Alignas(16) or _Alignas(32) on a
 *   buffer? (DMA descriptors, cache lines.)
 */
