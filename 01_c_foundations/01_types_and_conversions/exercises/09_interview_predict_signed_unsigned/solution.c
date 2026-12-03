/*
 * Solution 09 - Predict the output: signed meets unsigned
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 *   Expected warning: -Wsign-compare
 *   Expected warning: -Wsign-conversion (only if you add -Wsign-conversion)
 *
 * Output on a 64-bit Linux PC:
 *   1: >6
 *   2: not less
 *   3: different
 *   4: equal
 *   5: less
 *   6: not positive
 *   7: positive
 *   8: longer
 *
 * The fix for every line is the same: don't mix signed and unsigned in one
 * comparison. Convert explicitly, after checking the value fits, or compare
 * in a type that holds both ranges (for example int64_t).
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    unsigned int a = 6;
    int b = -20;
    printf("1: %s\n", a + b > 6 ? ">6" : "<=6");
    /* why: b converts to unsigned: 6 + 4294967276 = 4294967282 */

    int i = -1;
    unsigned int u = 1;
    printf("2: %s\n", i < u ? "less" : "not less");
    /* why: i converts to unsigned: UINT_MAX < 1 is false */

    int8_t s8 = -1;
    uint8_t u8 = 255;
    printf("3: %s\n", s8 == u8 ? "equal" : "different");
    /* why: both promote to int: -1 vs 255 */

    int32_t x = -1;
    uint32_t y = 0xFFFFFFFF;
    printf("4: %s\n", x == y ? "equal" : "different");
    /* why: same rank: x converts to 0xFFFFFFFF */

    long l = -1;
    printf("5: %s\n", l < 1u ? "less" : "not less");
    /* why: long holds every unsigned int, so 1u becomes long */

    uint16_t us = 0;
    printf("6: %s\n", us - 1 > 0 ? "positive" : "not positive");
    /* why: us promotes to int: -1 > 0 is false */

    size_t len = 0;
    printf("7: %s\n", len - 1 > 0 ? "positive" : "not positive");
    /* why: size_t arithmetic wraps to SIZE_MAX */

    printf("8: %s\n", strlen("ab") - strlen("abc") > 0 ? "longer" : "shorter");
    /* why: 2 - 3 in size_t wraps to SIZE_MAX */
    return 0;
}
