/*
 * frame_chain.c - stack frames, observed: each call goes deeper, a return frees the space
 *
 * Each call pushes a frame below its caller's (the stack grows down on
 * x86-64, AArch64 and Cortex-M). When a function returns, its frame is
 * released, and the next call made from the same place reuses that space.
 *
 *  higher addresses
 *   +-----------------------+
 *   | main's frame          |
 *   +-----------------------+ <- frame address of level 0
 *   | return address        |
 *   | saved frame pointer   |
 *   | locals of level 0     |
 *   +-----------------------+ <- frame address of level 1 (lower)
 *   | ...                   |
 *  lower addresses
 *
 * Built at -O0 with frame pointers so every call really makes a frame (the
 * optimiser would otherwise inline or merge these functions).
 *
 * EMB-EXTRA-FLAGS: -O0 -fno-omit-frame-pointer
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fno-omit-frame-pointer frame_chain.c -o frame_chain && ./frame_chain
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define LEVELS 4
static uintptr_t s_frames[LEVELS];

/* Records its own frame address, then calls itself one level deeper. */
static void level(int n) {
    s_frames[n] = (uintptr_t)__builtin_frame_address(0);
    if (n + 1 < LEVELS) {
        level(n + 1);
    }
}

static uintptr_t s_big_frame;
static uintptr_t s_small_frame;

static void big_locals(void) {
    volatile uint8_t buf[512];
    memset((void *)buf, 0, sizeof buf);
    s_big_frame = (uintptr_t)__builtin_frame_address(0);
}

static void small_locals(void) {
    volatile uint8_t x = 0;
    (void)x;
    s_small_frame = (uintptr_t)__builtin_frame_address(0);
}

/* Calls big_locals() and then small_locals() from the same place. */
static uintptr_t caller_of_both(void) {
    big_locals();
    small_locals();
    return (uintptr_t)__builtin_frame_address(0);
}

int main(void) {
    printf("--- 1. Each call is deeper (at a lower address) ---\n");
    level(0);
    for (int i = 1; i < LEVELS; i++) {
        printf("level %d frame below level %d? %s  (%td bytes lower)\n", i, i - 1,
               s_frames[i] < s_frames[i - 1] ? "yes" : "no",
               (ptrdiff_t)(s_frames[i - 1] - s_frames[i]));
    }

    printf("\n--- 2. A returned frame's space is reused by the next call ---\n");
    const uintptr_t caller = caller_of_both();
    printf("big_locals frame below its caller?       %s\n",
           s_big_frame < caller ? "yes" : "no");
    printf("small_locals got the same frame address? %s  (big_locals' space was released)\n",
           s_small_frame == s_big_frame ? "yes" : "no");

    printf("\n--- 3. Every frame holds a return address into the code ---\n");
    printf("main's return address is set? %s  (it points back into the C start-up code)\n",
           __builtin_return_address(0) != NULL ? "yes" : "no");
    return 0;
}
