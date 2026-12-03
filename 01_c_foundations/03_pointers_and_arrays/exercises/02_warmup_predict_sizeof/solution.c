/*
 * Solution 02 - Predict the output: sizeof
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 *   Expected warning: -Wsizeof-array-argument (see the note on line 10)
 *
 * Output on a 64-bit PC:
 *    1: 32
 *    2: 8
 *    3: 4
 *    4: 5
 *    5: 8
 *    6: 4
 *    7: 30
 *    8: 10
 *    9: 8
 *   10: 8
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static size_t param_size(const uint32_t regs[8]) {
    return sizeof regs; /* regs is really a pointer here: the compiler warns about this */
}

int main(void) {
    uint32_t regs[8] = {0};
    uint32_t *p = regs;
    char name[] = "SPI1";
    const char *label = "SPI1";
    uint16_t grid[3][5] = {{0}};

    printf(" 1: %zu\n", sizeof regs);      /* 32: the whole array, 8 x 4 bytes        */
    printf(" 2: %zu\n", sizeof p);         /*  8: a pointer                           */
    printf(" 3: %zu\n", sizeof *p);        /*  4: one uint32_t                        */
    printf(" 4: %zu\n", sizeof name);      /*  5: "SPI1" plus the '\0' terminator     */
    printf(" 5: %zu\n", sizeof label);     /*  8: a pointer to the literal            */
    printf(" 6: %zu\n", strlen(label));    /*  4: characters before the '\0'          */
    printf(" 7: %zu\n", sizeof grid);      /* 30: 3 x 5 x 2 bytes                     */
    printf(" 8: %zu\n", sizeof grid[0]);   /* 10: one row of 5 uint16_t               */
    printf(" 9: %zu\n", sizeof &regs);     /*  8: pointer to an array is a pointer    */
    printf("10: %zu\n", param_size(regs)); /*  8: an array parameter is a pointer     */
    return 0;
}
