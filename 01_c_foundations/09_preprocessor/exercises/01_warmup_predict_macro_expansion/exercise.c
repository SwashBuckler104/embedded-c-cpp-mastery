/*
 * Exercise 01 - warm-up (10 min) - Predict the output: macro expansion
 *
 * TASK
 *   Do NOT run this program yet. Expand each macro by hand (it is pure text
 *   substitution), then work out the value. Write it in each "guess:" comment.
 *   Then build, run, and compare.
 *
 *   To see what the preprocessor really produced, run:
 *     gcc -E exercise.c | tail -20
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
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

    printf("1: %d\n", DOUBLE(2) * 10);         /* guess: */
    printf("2: %d\n", TRIPLE(1 + 1));          /* guess: */
    printf("3: %d\n", SQ(2 + 1));              /* guess: */
    printf("4: %d\n", 36 / SQ(3));             /* guess: */
    printf("5: %d\n", MAX(i++, 2));            /* guess: */
    printf("6: %d\n", i);                      /* guess: */
    printf("7: %d\n", HALF(7.0) > 3 ? 1 : 0);  /* guess: */
    printf("8: %d\n", NEG(j - 5));             /* guess: */
    printf("9: %d\n", SQ(SQ(2)));              /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. DOUBLE(2) * 10 becomes 2 + 2 * 10.
 *
 * 2. MAX(i++, 2) becomes ((i++) > (2) ? (i++) : (2)). The condition
 *    increments i once and the chosen branch increments it again. That is
 *    well defined, because ?: has a sequence point after the condition.
 *
 * 3. NEG(j - 5) becomes -j - 5, not -(j - 5). HALF(7.0) is 3.5, a double,
 *    because macros have no types.
 */
