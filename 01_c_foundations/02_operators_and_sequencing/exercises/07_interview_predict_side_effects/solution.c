/*
 * Solution 07 - Predict the output: side effects and short-circuiting
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *   1: 1 1
 *   2: 2 1
 *   3: 1 0
 *   4: 2 1 3
 *   5: 3 1 2
 *   6: 4 -1
 *   7: 3 0
 *
 * Line 8 is undefined behaviour. In *p++ + *p, p is modified (p++) and read
 * (the second *p) with no sequence point in between, so the compiler may
 * evaluate them in either order, or do anything else. Enable the block and
 * both compilers say so:
 *   GCC:   operation on 'p' may be undefined [-Wsequence-point]
 *   Clang: unsequenced modification and access to 'p' [-Wunsequenced]
 * The fix is two statements: k = p[0] + p[1]; p++;
 */
#include <stddef.h>
#include <stdio.h>

int main(void) {
    int i = 0, j = 0, k;

    if (i++ || j++) { /* i++ gives 0 (false), so j++ runs too */
    }
    printf("1: %d %d\n", i, j);

    if (i++ || j++) { /* i++ gives 1 (true): j++ is skipped */
    }
    printf("2: %d %d\n", i, j);

    if (--i && j--) { /* --i gives 1 (true), so j-- runs: it gives 1 and j becomes 0 */
    }
    printf("3: %d %d\n", i, j);

    k = (i++, j++, i + j); /* comma: i becomes 2, j becomes 1, then k = 2 + 1 */
    printf("4: %d %d %d\n", i, j, k);

    k = i > j ? i++ : j++; /* 2 > 1: k = i++ = 2, i becomes 3; j++ never runs */
    printf("5: %d %d %d\n", i, j, k);

    int n = 4, loops = 0;
    while (n-- > 0) { /* body runs for n = 4, 3, 2, 1; the final failed test still decrements */
        loops++;
    }
    printf("6: %d %d\n", loops, n);

    n = 4;
    loops = 0;
    while (--n > 0) { /* body runs for n = 3, 2, 1 */
        loops++;
    }
    printf("7: %d %d\n", loops, n);

#if 0 /* undefined behaviour: see the header */
    int a[3] = {10, 20, 30};
    int *p = a;
    k = *p++ + *p;
    printf("8: %d %td\n", k, p - a);
#endif
    return 0;
}
