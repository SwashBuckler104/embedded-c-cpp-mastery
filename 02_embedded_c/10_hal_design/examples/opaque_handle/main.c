/*
 * main.c - using a module only through an opaque handle
 *
 * filter.h declares "struct filter" but never shows its fields. This file
 * can hold and pass a filter_t *, but writing f->sum here would not compile:
 * "invalid use of incomplete type 'struct filter'". Only filter.c, where the
 * struct is defined, can touch the state. Instances come from a fixed pool
 * inside filter.c, so there is no malloc.
 *
 *   filter.h   the public interface: an incomplete type + functions
 *   filter.c   the struct definition, the pool, the functions
 *   main.c     this file: a user of the module
 *
 * Build and run (from this folder, both .c files together):
 *   gcc -std=c17 -Wall -Wextra -g main.c filter.c -o opaque_handle && ./opaque_handle
 */
#include <stddef.h>
#include <stdio.h>

#include "filter.h"

int main(void) {
    printf("--- 1. A moving average over a window of 4 ---\n");
    filter_t *f = filter_open(4);
    if (f == NULL) {
        return 1;
    }
    const int32_t in[] = {10, 20, 30, 40, 50};
    for (size_t i = 0; i < 5; i++) {
        printf("push %d -> average %d\n", (int)in[i], (int)filter_push(f, in[i]));
    }
    printf("(after 50, the 10 has dropped out of the window)\n");
    filter_close(f);

    printf("\n--- 2. Independent instances from a fixed pool of 4 ---\n");
    filter_t *a = filter_open(2);
    filter_t *b = filter_open(2);
    filter_t *c = filter_open(2);
    filter_t *d = filter_open(2);
    if (a == NULL || b == NULL || c == NULL || d == NULL) {
        return 1;
    }
    filter_push(a, 100);
    printf("b after one push of -6: %d   (a's samples don't affect b)\n", (int)filter_push(b, -6));
    printf("a fifth filter_open: %s   (pool full: a clear failure, not a heap crash)\n",
           filter_open(2) == NULL ? "NULL" : "got one");
    filter_close(c);
    printf("after closing one: %s\n", filter_open(2) == c ? "the closed slot is reused" : "?");
    printf("filter_open(0) is %s, filter_open(%u) is %s   (invalid windows)\n",
           filter_open(0) == NULL ? "NULL" : "?", FILTER_MAX_WINDOW + 1u,
           filter_open(FILTER_MAX_WINDOW + 1u) == NULL ? "NULL" : "?");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A moving average over a window of 4 ---
 *   push 10 -> average 10
 *   push 20 -> average 15
 *   push 30 -> average 20
 *   push 40 -> average 25
 *   push 50 -> average 35
 *   (after 50, the 10 has dropped out of the window)
 *
 *   --- 2. Independent instances from a fixed pool of 4 ---
 *   b after one push of -6: -6   (a's samples don't affect b)
 *   a fifth filter_open: NULL   (pool full: a clear failure, not a heap crash)
 *   after closing one: the closed slot is reused
 *   filter_open(0) is NULL, filter_open(17) is NULL   (invalid windows)
 */
