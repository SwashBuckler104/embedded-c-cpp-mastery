/*
 * Solution 01 - Predict the output: macro expansion
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *   1: 22
 *   2: 6
 *   3: 9
 *   4: 4
 *   5: 4
 *   6: 5
 *   7: 1
 *   8: -8
 *   9: 16
 *
 * The rules this shows: parenthesise every parameter and the whole body, and
 * never pass an argument with side effects (i++) to a macro. When you can,
 * use a static inline function instead: it has types and evaluates its
 * arguments exactly once.
 */
#include <stdio.h>

#define DOUBLE(x) x + x
#define TRIPLE(x) (3 * (x))
#define SQ(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define HALF(x) ((x) / 2)
#define NEG(x) -x

int main(void) {
    int i = 3, j = 3;

    printf("1: %d\n", DOUBLE(2) * 10);         /* 2 + 2 * 10 */
    printf("2: %d\n", TRIPLE(1 + 1));          /* 3 * (1 + 1): the parameter is parenthesised */
    printf("3: %d\n", SQ(2 + 1));              /* (2 + 1) * (2 + 1) */
    printf("4: %d\n", 36 / SQ(3));             /* 36 / ((3) * (3)) */
    printf("5: %d\n", MAX(i++, 2));            /* 3 > 2, then the second i++ gives 4 */
    printf("6: %d\n", i);                      /* i was incremented twice */
    printf("7: %d\n", HALF(7.0) > 3 ? 1 : 0);  /* 3.5 > 3 */
    printf("8: %d\n", NEG(j - 5));             /* -j - 5 = -3 - 5 */
    printf("9: %d\n", SQ(SQ(2)));              /* (2*2) * (2*2) */
    return 0;
}
