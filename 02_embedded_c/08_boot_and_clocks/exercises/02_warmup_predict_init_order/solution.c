/*
 * Solution 02 - Predict the output: what runs before and after main
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output on Linux:
 *   early 5    constructor priority 101 runs first; g_value is 5 from .data
 *   late 10    then priority 200; early doubled g_value
 *   plain 11   constructors without a priority run last; late added 1
 *   main 11    main starts only after every constructor
 *   bye2       exit runs atexit handlers in reverse order of registration
 *   bye1
 *   d200       destructors run in reverse priority order: 200 before 101
 *   d101
 *
 * On a Cortex-M the startup code calls the .init_array functions before
 * main, so the first three lines would appear. main never returns, so the
 * rest never happens.
 */
#include <stdio.h>
#include <stdlib.h>

static int g_value = 5;

__attribute__((constructor(200))) static void late(void) {
    printf("late %d\n", g_value);
    g_value += 1;
}

__attribute__((constructor(101))) static void early(void) {
    printf("early %d\n", g_value);
    g_value *= 2;
}

__attribute__((constructor)) static void plain(void) {
    printf("plain %d\n", g_value);
}

__attribute__((destructor(101))) static void d101(void) {
    printf("d101\n");
}

__attribute__((destructor(200))) static void d200(void) {
    printf("d200\n");
}

static void bye1(void) {
    printf("bye1\n");
}

static void bye2(void) {
    printf("bye2\n");
}

int main(void) {
    printf("main %d\n", g_value);
    atexit(bye1);
    atexit(bye2);
    return 0;
}
