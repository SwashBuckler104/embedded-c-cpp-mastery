/*
 * Exercise 01 - warm-up (5-10 min) - Predict the output: struct sizes
 *
 * TASK
 *   Do NOT run this program yet. Read the structs and write down the number
 *   each line of main() will print (fill in the "guess:" comments). Then
 *   build, run, and compare. For every line you got wrong, work out why.
 *
 *   Assume x86-64 Linux (System V ABI): int is 4 bytes, double is 8 bytes
 *   with 8-byte alignment.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with the layout of each struct.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct A { char c; int i; };
struct B { char c; double d; char e; };
struct C { double d; char c; char e; };
struct D { char c[3]; };
struct E { uint16_t s; uint8_t b; };
struct F { struct E e; uint8_t x; };

int main(void) {
    printf("1: %zu\n", sizeof(struct A));      /* guess: */
    printf("2: %zu\n", sizeof(struct B));      /* guess: */
    printf("3: %zu\n", sizeof(struct C));      /* guess: */
    printf("4: %zu\n", sizeof(struct D));      /* guess: */
    printf("5: %zu\n", sizeof(struct E));      /* guess: */
    printf("6: %zu\n", sizeof(struct F));      /* guess: */
    printf("7: %zu\n", offsetof(struct B, e)); /* guess: */
    printf("8: %zu\n", _Alignof(struct C));    /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Place each member at the next offset that is a multiple of its
 *    alignment. Then round the total up to the largest alignment in the
 *    struct.
 *
 * 2. A nested struct is aligned to *its* alignment (here 2 for struct E),
 *    and keeps its own tail padding inside.
 *
 * 3. On 32-bit x86 (i386 System V), double inside a struct is only 4-byte
 *    aligned, so line 2 differs there. Layout is an ABI property, not a C
 *    language one.
 */
