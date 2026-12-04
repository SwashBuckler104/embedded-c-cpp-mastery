/*
 * Solution 01 - Predict the output: struct sizes
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output on x86-64 Linux:
 *   1: 8
 *   2: 24
 *   3: 16
 *   4: 3
 *   5: 4
 *   6: 6
 *   7: 16
 *   8: 8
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
    printf("1: %zu\n", sizeof(struct A));      /*  8: c@0, pad 3, i@4                   */
    printf("2: %zu\n", sizeof(struct B));      /* 24: c@0, pad 7, d@8, e@16, tail pad 7 */
    printf("3: %zu\n", sizeof(struct C));      /* 16: d@0, c@8, e@9, tail pad 6         */
    printf("4: %zu\n", sizeof(struct D));      /*  3: all chars, alignment 1, no pad    */
    printf("5: %zu\n", sizeof(struct E));      /*  4: s@0, b@2, tail pad 1              */
    printf("6: %zu\n", sizeof(struct F));      /*  6: e@0 (4 bytes with its pad), x@4,
                                                      tail pad 1 to alignment 2         */
    printf("7: %zu\n", offsetof(struct B, e)); /* 16: right after the 8-byte double     */
    printf("8: %zu\n", _Alignof(struct C));    /*  8: the largest member alignment      */
    return 0;
}
