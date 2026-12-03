/*
 * Exercise 07 - interview (10-15 min) - Predict the output: #, ## and expansion order
 *
 * TASK
 *   Do NOT run this program yet. Work out what each line prints and write it
 *   in the "guess:" comment. Then build, run, and compare.
 *
 *   Bonus question (not checked): would "int FOO = 10;" compile after these
 *   definitions?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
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
    printf("1: %s\n", STR(VERSION));          /* guess: */
    printf("2: %s\n", XSTR(VERSION));         /* guess: */
    printf("3: %s\n", STR(a   +   b));        /* guess: */
    printf("4: %s\n", XSTR(CAT(V, ERSION)));  /* guess: */
    printf("5: %X\n", REG(2));                /* guess: */
    printf("6: %s\n", XSTR(XCAT(UART, 1)));   /* guess: */
    printf("7: %s\n", STR("hi"));             /* guess: */
    printf("8: %s\n", XSTR(FOO));             /* guess: */
    printf("9: %s\n", XSTR(TWICE(VERSION)));  /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. #x and a##b act on the arguments AS WRITTEN, before those arguments are
 *    macro-expanded. An argument that isn't next to # or ## is fully expanded
 *    first. That is why the two-level XSTR / XCAT trick exists.
 *
 * 2. Stringizing collapses runs of whitespace to one space, and it escapes the
 *    quotes of string literals inside the argument.
 *
 * 3. A macro is never expanded inside its own expansion, so FOO becomes
 *    FOO + 1 and stops there. On line 4, CAT(V, ERSION) is expanded BEFORE
 *    STR sees it, because XSTR takes it as a plain argument. The pasted token
 *    VERSION is then rescanned and expanded too.
 */
