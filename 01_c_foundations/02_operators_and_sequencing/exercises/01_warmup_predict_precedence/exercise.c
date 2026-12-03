/*
 * Exercise 01 - warm-up (10 min) - Predict the output: operator precedence
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down the number each
 *   line will print (fill in the "guess:" comments). Then build, run, and
 *   compare. For every line you got wrong, work out why before moving on.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Expected warning: -Wparentheses
 *   Several lines draw a "suggest parentheses" warning. They are precedence
 *   traps on purpose. In real code, the warning is telling you to add the
 *   parentheses that say what you mean. (Make your guesses before you build:
 *   the warnings give some answers away.)
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stdio.h>

int main(void) {
    unsigned s = 0x06, a = 3, b = 5;
    int i = 10;

    printf(" 1: %u\n", s & 0x04 == 0x04);     /* guess: */
    printf(" 2: %u\n", (s & 0x04) == 0x04);   /* guess: */
    printf(" 3: %u\n", 1u << 2 + 1);          /* guess: */
    printf(" 4: %u\n", a + b ? 100u : 200u);  /* guess: */
    printf(" 5: %d\n", 1 + 2 * 3 % 4);        /* guess: */
    printf(" 6: %d\n", !i + 1);               /* guess: */
    printf(" 7: %d\n", !!i);                  /* guess: */
    printf(" 8: %d\n", a < b == 1);           /* guess: */
    printf(" 9: %u\n", ~0u >> 28);            /* guess: */
    printf("10: %d\n", (i++, i * 2));         /* guess: */
    printf("11: %u\n", a | b & 1u);           /* guess: */
    printf("12: %d\n", -i / 4 * 4);           /* guess: */
    printf("13: %d\n", 7 > 3 > 1);            /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. From tightest to loosest: postfix, unary (! ~ ++ -- - * &), * / %, + -,
 *    << >>, < <= > >=, == !=, &, ^, |, &&, ||, ?:, assignment, comma.
 *
 * 2. == binds tighter than &, and + binds tighter than <<. Both are historical
 *    accidents.
 *
 * 3. Comparisons give an int 0 or 1, and they group left to right, so
 *    7 > 3 > 1 is (7 > 3) > 1. Line 10's comma operator runs i++ first, then
 *    gives i * 2.
 */
