/*
 * Exercise 02 - warm-up (5 min) - Predict the output: static locals and shadowing
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down the number each
 *   line will print (fill in the "guess:" comments). Then build, run, and
 *   compare. For every line you got wrong, work out why before moving on.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Expected warning: -Wshadow (only if you add -Wshadow)
 *   The g inside shadow() hides the file-scope g on purpose. -Wshadow points
 *   that out, which is why it belongs in every firmware build.
 *
 *   solution.c has the answers with an explanation for each line.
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
    printf("1: %d\n", counter());   /* guess: */
    printf("2: %d\n", counter());   /* guess: */
    printf("3: %d\n", fresh());     /* guess: */
    printf("4: %d\n", fresh());     /* guess: */
    printf("5: %d\n", shadow());    /* guess: */
    printf("6: %d\n", g);           /* guess: */
    printf("7: %d\n", shadow());    /* guess: */
    int sum = counter() + counter();
    printf("8: %d\n", sum);         /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. static int n = 10; inside a function is initialised once, before main
 *    runs. It is not an assignment that happens on every call.
 *
 * 2. The g inside shadow() is a different object that hides the file-scope g.
 *
 * 3. On line 8 the two calls happen in an unspecified order, but addition
 *    doesn't care.
 */
