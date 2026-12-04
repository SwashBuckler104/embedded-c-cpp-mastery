/*
 * stack_growth.c - every call pushes a frame, and the stack grows down
 *
 * A call pushes a frame (return address, saved registers, locals) onto a
 * stack that grows towards lower addresses on x86-64 and ARM:
 *
 *   high   [ main's frame        ]  <- anchor
 *          [ depth_probe(10)     ]
 *          [ depth_probe(9)      ]
 *          ...
 *   low    [ depth_probe(0)      ]  <- deepest local; anchor - here = bytes used
 *
 * On an MCU with a 2 KB task stack, deep recursion or a big local array is
 * the classic silent killer: the stack runs into .bss or another task's stack.
 *
 * The functions that measure are marked no_sanitize("address"): with
 * -fsanitize=address, ASan may move locals onto a heap "fake stack" to catch
 * use-after-return, and their addresses would say nothing about the real
 * stack.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g stack_growth.c -o stack_growth && ./stack_growth
 */
#include <stdint.h>
#include <stdio.h>

#define REAL_STACK __attribute__((no_sanitize("address")))

/* Recurses depth more times, then returns how far below top its local is. */
__attribute__((noinline)) REAL_STACK static uintptr_t depth_probe(int depth, uintptr_t top) {
    /* volatile forces a real 64-byte array in every frame */
    volatile uint8_t local[64];
    local[0] = (uint8_t)depth;
    if (depth == 0) {
        return top - (uintptr_t)&local[0];
    }
    const uintptr_t used = depth_probe(depth - 1, top);
    /* using local after the call keeps the frame alive (no tail call) */
    local[1] = local[0];
    return used;
}

__attribute__((noinline)) REAL_STACK static uintptr_t measure_eleven_frames(void) {
    volatile int anchor = 0;
    return depth_probe(10, (uintptr_t)&anchor);
}

int main(void) {
    printf("--- 1. Eleven nested calls, each with a 64-byte local array ---\n");
    const uintptr_t used = measure_eleven_frames();
    printf("bytes used: about %lu  (about %lu per frame)\n", (unsigned long)used,
           (unsigned long)(used / 11u));
    printf("positive, so the deeper frames are at LOWER addresses: the stack grows down\n");

    printf("\n--- 2. A frame costs more than its locals ---\n");
    printf("at least 11 x 64 = 704 bytes? %s  (the arrays alone)\n", used >= 704u ? "yes" : "no");
    printf("the rest is return addresses, saved registers and alignment padding\n");
    return 0;
}
