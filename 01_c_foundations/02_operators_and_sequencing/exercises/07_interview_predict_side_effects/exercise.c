/*
 * Exercise 07 - interview (10 min) - Predict the output: side effects and short-circuiting
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down what each line
 *   will print (fill in the "guess:" comments). Then build, run, and compare.
 *
 *   Line 8 is inside #if 0, so it is not compiled. Decide what it would print.
 *   If you think there is no single right answer, write "undefined" and say why.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stddef.h>
#include <stdio.h>

int main(void) {
    int i = 0, j = 0, k;

    if (i++ || j++) {
    }
    printf("1: %d %d\n", i, j); /* guess: */

    if (i++ || j++) {
    }
    printf("2: %d %d\n", i, j); /* guess: */

    if (--i && j--) {
    }
    printf("3: %d %d\n", i, j); /* guess: */

    k = (i++, j++, i + j);
    printf("4: %d %d %d\n", i, j, k); /* guess: */

    k = i > j ? i++ : j++;
    printf("5: %d %d %d\n", i, j, k); /* guess: */

    int n = 4, loops = 0;
    while (n-- > 0) {
        loops++;
    }
    printf("6: %d %d\n", loops, n); /* guess: */

    n = 4;
    loops = 0;
    while (--n > 0) {
        loops++;
    }
    printf("7: %d %d\n", loops, n); /* guess: */

#if 0
    int a[3] = {10, 20, 30};
    int *p = a;
    k = *p++ + *p;
    printf("8: %d %td\n", k, p - a); /* guess: */
#endif
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. || stops as soon as the left side is true. && stops as soon as the left
 *    side is false. The postfix ++ gives the old value.
 *
 * 2. Only the chosen arm of ?: is evaluated.
 *
 * 3. Look for an expression that modifies a variable and also reads it
 *    somewhere else, with no sequence point in between. When you're done,
 *    change "#if 0" to "#if 1" and build again: read what the compiler says.
 */
