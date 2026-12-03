/*
 * static_locals.c - a static local variable keeps its value between calls
 *
 * A static local lives for the whole program (in .data or .bss, not on the
 * stack). It is initialised once, before main runs, and keeps its value
 * between calls. Its NAME is still only visible inside its function.
 *
 *   call_count():  static n  -> one n for the whole program, in .bss
 *   auto_count():  plain n   -> a new n on the stack at every call
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g static_locals.c -o static_locals && ./static_locals
 */
#include <stdint.h>
#include <stdio.h>

static uint32_t call_count(void) {
    static uint32_t n; /* zero-initialised once, in .bss */
    return ++n;
}

static uint32_t auto_count(void) {
    uint32_t n = 0; /* on the stack, created again on every call */
    return ++n;
}

/* A classic embedded use: remember the previous sample, for edge detection. */
static int rising_edge(int level) {
    static int prev; /* 0 at start-up */
    const int edge = level != 0 && prev == 0;
    prev = level;
    return edge;
}

int main(void) {
    printf("--- 1. A static local persists; an automatic one doesn't ---\n");
    uint32_t c1 = call_count();
    uint32_t c2 = call_count();
    uint32_t a1 = auto_count();
    uint32_t a2 = auto_count();
    printf("call_count() twice: %u, %u\n", (unsigned)c1, (unsigned)c2);
    printf("auto_count() twice: %u, %u\n", (unsigned)a1, (unsigned)a2);

    printf("\n--- 2. An edge detector keeps its previous input ---\n");
    const int levels[] = {0, 1, 1, 0, 1};
    for (int i = 0; i < 5; i++) {
        printf("input %d -> rising edge? %s\n", levels[i], rising_edge(levels[i]) ? "yes" : "no");
    }
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A static local persists; an automatic one doesn't ---
 *   call_count() twice: 1, 2
 *   auto_count() twice: 1, 1
 *
 *   --- 2. An edge detector keeps its previous input ---
 *   input 0 -> rising edge? no
 *   input 1 -> rising edge? yes
 *   input 1 -> rising edge? no
 *   input 0 -> rising edge? no
 *   input 1 -> rising edge? yes
 */
