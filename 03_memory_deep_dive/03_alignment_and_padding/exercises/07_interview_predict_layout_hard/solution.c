/*
 * Solution 07 - Predict the output: unions, flexible arrays, _Alignas
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output on x86-64 Linux:
 *   1: 24
 *   2: 16
 *   3: 8
 *   4: 4
 *   5: 2
 *   6: 16
 *   7: 32
 *   8: 40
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
    /* 24: a@0, pad 7, b@8, c@16, tail pad 7 */
    printf("1: %zu\n", sizeof(struct S1));
    /* 16: a@0, c@1, pad 6, b@8 */
    printf("2: %zu\n", sizeof(struct S2));
    /*  8: largest member is 5 bytes, rounded up to alignment 4 */
    printf("3: %zu\n", sizeof(union U));
    /*  4: the strictest member is the uint32_t */
    printf("4: %zu\n", _Alignof(union U));
    /*  2: just len; the flexible array adds nothing */
    printf("5: %zu\n", sizeof(struct S3));
    /* 16: blob must start on a 16-byte boundary */
    printf("6: %zu\n", offsetof(struct S4, blob));
    /* 32: 16 + 4 = 20, rounded up to the struct alignment of 16 */
    printf("7: %zu\n", sizeof(struct S4));
    /* 40: 2 x 16 + 1 = 33, rounded up to alignment 8 */
    printf("8: %zu\n", sizeof(struct S5));
    return 0;
}
