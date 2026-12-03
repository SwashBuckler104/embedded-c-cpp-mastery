/*
 * Solution 02 - Predict the type of an expression
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output on a 64-bit Linux PC:
 *    1: int
 *    2: int
 *    3: unsigned int
 *    4: long
 *    5: unsigned int
 *    6: unsigned long
 *    7: float
 *    8: double
 *    9: int
 *   10: int
 *   11: unsigned char
 *   12: unsigned int
 *   13: long
 *   14: unsigned int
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

    printf(" 1: %s\n", TYPE_NAME(u8 + u8));  /* both promote to int */
    printf(" 2: %s\n", TYPE_NAME(u16 * u16));  /* both promote to int: 65535 * 65535 overflows! */
    printf(" 3: %s\n", TYPE_NAME(u32 + i32));  /* same rank, one unsigned: unsigned wins */
    printf(" 4: %s\n", TYPE_NAME(i64 + u32));  /* long holds every unsigned int value */
    printf(" 5: %s\n", TYPE_NAME(u8 + 1u));  /* u8 -> int, then int meets unsigned */
    printf(" 6: %s\n", TYPE_NAME(n - 1));  /* size_t is unsigned long */
    printf(" 7: %s\n", TYPE_NAME(f * 2));  /* the int 2 converts to float */
    printf(" 8: %s\n", TYPE_NAME(f * 2.0));  /* 2.0 is a double: f converts */
    printf(" 9: %s\n", TYPE_NAME(-u8));  /* unary minus promotes too */
    printf("10: %s\n", TYPE_NAME(u8 << 1));  /* type of the promoted left operand */
    printf("11: %s\n", TYPE_NAME((uint8_t)(u8 << 1)));  /* the cast decides */
    printf("12: %s\n", TYPE_NAME(0x7FFFFFFF + 1u));  /* int meets unsigned int */
    printf("13: %s\n", TYPE_NAME(2147483648));  /* too big for int: becomes long */
    printf("14: %s\n", TYPE_NAME(u8 ? u16 : u32));  /* both arms convert to a common type */
    return 0;
}
