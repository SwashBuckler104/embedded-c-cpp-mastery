/*
 * Exercise 02 - warm-up (10 min) - Predict the output: what runs before and after main
 *
 * GCC and Clang let C code run functions before main (constructors, listed in
 * .init_array) and after it (destructors, in .fini_array). On a microcontroller
 * the startup code runs the constructors, and the destructors usually never
 * run, because main never returns. On Linux they all run.
 *
 * TASK
 *   Do NOT run this program yet. Write down the lines it prints, in order, in
 *   the GUESS list at the bottom. Then build, run, and compare.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answer, with the reason for each line.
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

/*
 * GUESS (one printed line each, in order):
 *   1:
 *   2:
 *   3:
 *   4:
 *   5:
 *   6:
 *   7:
 *   8:
 *
 * HINTS (read one at a time)
 *
 * 1. g_value is in .data, so it holds 5 before any code runs. Constructors
 *    with a priority run in increasing priority order, and constructors
 *    without one run after all of those.
 *
 * 2. exit (which returning from main calls) runs the atexit handlers in the
 *    reverse order of registration. Destructors run after those here, in the
 *    reverse of constructor order: the highest priority number first.
 */
