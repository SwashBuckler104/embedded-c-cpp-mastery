/*
 * Solution 02 - Predict the output: static locals and shadowing
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 *   Expected warning: -Wshadow (only if you add -Wshadow)
 *
 * Output:
 *   1: 10
 *   2: 11
 *   3: 10
 *   4: 10
 *   5: 101
 *   6: 5
 *   7: 102
 *   8: 25
 */
#include <stdio.h>

static int g = 5;

static int counter(void) {
    static int n = 10;
    return n++;
}

static int fresh(void) {
    int n = 10;
    return n++;
}

static int shadow(void) {
    static int g = 100;
    return ++g;
}

int main(void) {
    printf("1: %d\n", counter());   /* the static n persists; n++ gives the old value */
    printf("2: %d\n", counter());   /* n was 11 after the first call */
    printf("3: %d\n", fresh());     /* a fresh automatic n on every call */
    printf("4: %d\n", fresh());     /* still a fresh n */
    printf("5: %d\n", shadow());    /* shadow's own static g starts at 100 */
    printf("6: %d\n", g);           /* the file-scope g is untouched */
    printf("7: %d\n", shadow());    /* the static g remembers 101 */
    int sum = counter() + counter();
    printf("8: %d\n", sum);         /* 12 + 13 (in either order) */
    return 0;
}
