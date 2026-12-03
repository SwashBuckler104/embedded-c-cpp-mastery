/*
 * Exercise 01 - warm-up (5-10 min) - Predict the output: strings, sizes and lengths
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down the number each
 *   line will print (fill in the "guess:" comments). Then build, run, and
 *   compare. For every line you got wrong, work out why before moving on.
 *
 *   Assume a 64-bit PC: a pointer is 8 bytes.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Expected warning: -Wformat-truncation
 *   GCC can prove that line 10 doesn't fit in buf, and says so. (Make your
 *   guesses before you build: the warning gives part of an answer away.)
 *
 *   solution.c has the answers with an explanation for each line.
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

    printf(" 1: %zu\n", sizeof a);                                /* guess: */
    printf(" 2: %zu\n", sizeof p);                                /* guess: */
    printf(" 3: %zu\n", strlen(p));                               /* guess: */
    printf(" 4: %zu\n", sizeof b);                                /* guess: */
    printf(" 5: %zu\n", strlen(b));                               /* guess: */
    printf(" 6: %zu\n", sizeof c);                                /* guess: */
    printf(" 7: %zu\n", sizeof d);                                /* guess: */
    printf(" 8: %zu\n", strlen(d));                               /* guess: */
    printf(" 9: %zu\n", sizeof e);                                /* guess: */
    printf("10: %d\n", snprintf(buf, sizeof buf, "%d", 1234567)); /* guess: */
    printf("11: %zu\n", strlen(buf));                             /* guess: */
    printf("12: %zu\n", sizeof "\n");                             /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. sizeof counts the whole array, including the terminator and any unused
 *    space. strlen counts the characters before the first '\0'.
 *
 * 2. char c[3] = "CAN" is legal C: the array is exactly 3 bytes, and there is
 *    NO terminator. Adjacent string literals are joined by the compiler before
 *    anything else happens.
 *
 * 3. snprintf returns the length the output WOULD have had. With a 6-byte
 *    buffer, it stores at most 5 characters plus '\0'.
 */
