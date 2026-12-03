/*
 * Exercise 02 - warm-up (5 min) - Predict the output: sizeof
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down the number each
 *   line will print (fill in the "guess:" comments). Then build, run, and
 *   compare. For every line you got wrong, work out why before moving on.
 *
 *   Assume a 64-bit PC: int is 4 bytes, a pointer is 8 bytes.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Expected warning: -Wsizeof-array-argument
 *   (The compiler warns about param_size(). That warning is a clue for line 10.)
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static size_t param_size(const uint32_t regs[8]) {
    return sizeof regs;
}

int main(void) {
    uint32_t regs[8] = {0};
    uint32_t *p = regs;
    char name[] = "SPI1";
    const char *label = "SPI1";
    uint16_t grid[3][5] = {{0}};

    printf(" 1: %zu\n", sizeof regs);      /* guess: */
    printf(" 2: %zu\n", sizeof p);         /* guess: */
    printf(" 3: %zu\n", sizeof *p);        /* guess: */
    printf(" 4: %zu\n", sizeof name);      /* guess: */
    printf(" 5: %zu\n", sizeof label);     /* guess: */
    printf(" 6: %zu\n", strlen(label));    /* guess: */
    printf(" 7: %zu\n", sizeof grid);      /* guess: */
    printf(" 8: %zu\n", sizeof grid[0]);   /* guess: */
    printf(" 9: %zu\n", sizeof &regs);     /* guess: */
    printf("10: %zu\n", param_size(regs)); /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Only three things stop an array from turning into a pointer: sizeof,
 *    unary &, and a string literal used to initialise a char array.
 *
 * 2. &regs is a pointer (to a whole array). Every pointer has the same size.
 *
 * 3. A parameter written as "uint32_t regs[8]" is really "const uint32_t *regs".
 *    So line 10 is the same question as line 2.
 */
