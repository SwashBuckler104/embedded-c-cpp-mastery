/*
 * demo_ub_unsequenced.c - DELIBERATE undefined behaviour: unsequenced modifications
 *
 * Modifying a variable twice (or modifying it and reading it elsewhere) in
 * one expression, without a sequence point in between. There is no "right"
 * answer: GCC 11 prints 11 for this program, Clang 14 prints 10.
 *
 * No sanitizer detects this. The compiler does, and both warnings are part
 * of -Wall, so -Werror stops this code in a real project:
 *   GCC:   warning: operation on 'm' may be undefined [-Wsequence-point]
 *   Clang: warning: unsequenced modification and access to 'm' [-Wunsequenced]
 *
 * Build and run with both compilers and compare:
 *   gcc -std=c17 -Wall -Wextra -g -O0 demo_ub_unsequenced.c -o demo_ub_unsequenced && ./demo_ub_unsequenced
 *   clang -std=c17 -Wall -Wextra -g -O0 demo_ub_unsequenced.c -o demo_ub_unsequenced && ./demo_ub_unsequenced
 *
 * Expected warning: -Wsequence-point
 * Expected warning (clang): -Wunsequenced
 * No EMB-EXPECT marker: no sanitizer reports this, so the checker only builds it.
 */
#include <stdio.h>

static int demo(void) {
    int m = 5;
    int s = m + m++; /* undefined: is the left m read before or after m++? */
    return s;
}

int main(void) {
    printf("m + m++ with m = 5 gives %d with this compiler\n", demo());
    return 0;
}
