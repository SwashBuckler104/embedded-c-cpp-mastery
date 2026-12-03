/*
 * Solution 01 - Predict the output: strings, sizes and lengths
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 *   Expected warning: -Wformat-truncation
 *
 * Output on a 64-bit PC:
 *    1: 4
 *    2: 8
 *    3: 3
 *    4: 10
 *    5: 3
 *    6: 3
 *    7: 6
 *    8: 2
 *    9: 4
 *   10: 7
 *   11: 5
 *   12: 2
 *
 * Line 10 is how to detect truncation in real code: if snprintf returns a
 * value >= the buffer size, the output was cut short.
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    char a[] = "CAN";
    const char *p = "CAN";
    char b[10] = "CAN";
    char c[3] = "CAN";
    const char d[] = "ab\0cd";
    const char e[] = "x" "yz";
    char buf[6];
    (void)a;
    (void)c;

    printf(" 1: %zu\n", sizeof a);  /* 'C' 'A' 'N' '\0' */
    printf(" 2: %zu\n", sizeof p);  /* p is a pointer */
    printf(" 3: %zu\n", strlen(p));  /* the characters before '\0' */
    printf(" 4: %zu\n", sizeof b);  /* the declared size */
    printf(" 5: %zu\n", strlen(b));  /* the rest of b is zero-filled */
    printf(" 6: %zu\n", sizeof c);  /* exactly 3 bytes, no terminator */
    printf(" 7: %zu\n", sizeof d);  /* 'a' 'b' '\0' 'c' 'd' '\0' */
    printf(" 8: %zu\n", strlen(d));  /* strlen stops at the embedded '\0' */
    printf(" 9: %zu\n", sizeof e);  /* "xyz" plus '\0' */
    printf("10: %d\n", snprintf(buf, sizeof buf, "%d", 1234567));  /* the full length, 7 */
    printf("11: %zu\n", strlen(buf));  /* "12345": only 5 characters fit */
    printf("12: %zu\n", sizeof "\n");  /* a newline plus '\0' */
    return 0;
}
