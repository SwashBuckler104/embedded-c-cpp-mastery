/*
 * Solution 07 - Predict the output: #, ## and expansion order
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *   1: VERSION
 *   2: 3
 *   3: a + b
 *   4: 3
 *   5: 40004400
 *   6: 0x40011000
 *   7: "hi"
 *   8: FOO + 1
 *   9: 3 3
 *
 * Bonus: no. int FOO = 10; becomes int FOO + 1 = 10; which is a syntax error.
 */
#include <stdio.h>

#define VERSION 3
#define STR(x) #x
#define XSTR(x) STR(x)
#define CAT(a, b) a##b
#define XCAT(a, b) CAT(a, b)
#define REG(n) CAT(UART, n)
#define UART1 0x40011000
#define UART2 0x40004400
#define FOO FOO + 1 /* refers to itself */
#define TWICE(x) x x

int main(void) {
    printf("1: %s\n", STR(VERSION));          /* # uses the argument as written */
    printf("2: %s\n", XSTR(VERSION));         /* the argument is expanded first */
    printf("3: %s\n", STR(a   +   b));        /* whitespace collapses to one space */
    printf("4: %s\n", XSTR(CAT(V, ERSION)));  /* CAT pastes VERSION, which expands to 3 */
    printf("5: %X\n", REG(2));                /* CAT(UART, 2) -> UART2 -> 0x40004400 */
    printf("6: %s\n", XSTR(XCAT(UART, 1)));   /* XCAT(UART, 1) -> UART1 -> 0x40011000 */
    printf("7: %s\n", STR("hi"));             /* the quotes are kept, escaped */
    printf("8: %s\n", XSTR(FOO));             /* never expands inside itself */
    printf("9: %s\n", XSTR(TWICE(VERSION)));  /* TWICE(3) -> 3 3 */
    return 0;
}
