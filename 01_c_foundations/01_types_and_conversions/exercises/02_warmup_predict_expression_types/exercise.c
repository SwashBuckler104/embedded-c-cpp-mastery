/*
 * Exercise 02 - warm-up (10 min) - Predict the type of an expression
 *
 * TASK
 *   Do NOT run this program yet. Each line prints the TYPE of an expression,
 *   found with _Generic (it picks a string by the type of its first operand,
 *   without evaluating it). Write the type name in each "guess:" comment, then
 *   build, run and compare.
 *
 *   Assume a 64-bit Linux PC: int is 32 bits, long is 64 bits, uint8_t is
 *   unsigned char, uint16_t is unsigned short, uint32_t is unsigned int, and
 *   int64_t and size_t are long and unsigned long.
 *
 *   Possible answers: int, unsigned int, long, unsigned long, long long,
 *   float, double, unsigned char, unsigned short.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TYPE_NAME(x)                                                               \
    _Generic((x),                                                                  \
        unsigned char: "unsigned char", unsigned short: "unsigned short",          \
        int: "int", unsigned int: "unsigned int",                                  \
        long: "long", unsigned long: "unsigned long", long long: "long long",      \
        float: "float", double: "double", default: "other")

int main(void) {
    uint8_t u8 = 1;
    uint16_t u16 = 1;
    uint32_t u32 = 1;
    int32_t i32 = 1;
    int64_t i64 = 1;
    float f = 1.0f;
    size_t n = 1;

    printf(" 1: %s\n", TYPE_NAME(u8 + u8));             /* guess: */
    printf(" 2: %s\n", TYPE_NAME(u16 * u16));           /* guess: */
    printf(" 3: %s\n", TYPE_NAME(u32 + i32));           /* guess: */
    printf(" 4: %s\n", TYPE_NAME(i64 + u32));           /* guess: */
    printf(" 5: %s\n", TYPE_NAME(u8 + 1u));             /* guess: */
    printf(" 6: %s\n", TYPE_NAME(n - 1));               /* guess: */
    printf(" 7: %s\n", TYPE_NAME(f * 2));               /* guess: */
    printf(" 8: %s\n", TYPE_NAME(f * 2.0));             /* guess: */
    printf(" 9: %s\n", TYPE_NAME(-u8));                 /* guess: */
    printf("10: %s\n", TYPE_NAME(u8 << 1));             /* guess: */
    printf("11: %s\n", TYPE_NAME((uint8_t)(u8 << 1)));  /* guess: */
    printf("12: %s\n", TYPE_NAME(0x7FFFFFFF + 1u));     /* guess: */
    printf("13: %s\n", TYPE_NAME(2147483648));          /* guess: */
    printf("14: %s\n", TYPE_NAME(u8 ? u16 : u32));      /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Step 1, integer promotion: unsigned char and unsigned short become int
 *    (because int can hold all their values). Step 2, the usual arithmetic
 *    conversions pick a common type for the two operands.
 *
 * 2. If one operand is floating-point, the other converts to that floating
 *    type. 2 is an int constant and 2.0 is a double constant.
 *
 * 3. Signed and unsigned of the same rank: the result is unsigned. Different
 *    ranks: if the signed type can represent every value of the unsigned type,
 *    the result is the signed type. A decimal constant without a suffix takes
 *    the first of int, long, long long that fits. A shift has the type of its
 *    promoted LEFT operand.
 */
