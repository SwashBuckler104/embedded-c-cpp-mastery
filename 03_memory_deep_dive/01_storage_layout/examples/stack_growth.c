/*
 * stack_growth.c - every call pushes a frame (return address, saved
 * registers, locals) onto a stack that grows towards lower addresses on
 * x86-64 and ARM. Measure how much one frame of this function costs.
 * On an MCU with a 2 KB task stack, deep recursion or a large local array is
 * the classic silent killer: the stack runs into .bss or another task's stack.
 *
 * Sanitizer note: with ASAN_OPTIONS=detect_stack_use_after_return=1 (set by
 * this repo's presets), ASan moves instrumented locals onto a heap-allocated
 * "fake stack" so it can catch use-after-return. Addresses of locals then say
 * nothing about the real stack, so the two functions that measure it opt out
 * of ASan instrumentation with no_sanitize("address").
 */
#include <stdint.h>
#include <stdio.h>

#include "emb/compiler.h"
#include "emb_test.h"

#define EMB_REAL_STACK __attribute__((no_sanitize("address")))

EMB_NOINLINE EMB_REAL_STACK static uintptr_t depth_probe(int depth, uintptr_t top) {
    volatile uint8_t local[64]; /* force a real frame */
    local[0] = (uint8_t)depth;
    if (depth == 0) {
        return top - (uintptr_t)&local[0];
    }
    const uintptr_t used = depth_probe(depth - 1, top);
    local[1] = local[0]; /* keep the frame alive across the call (no tail call) */
    return used;
}

EMB_NOINLINE EMB_REAL_STACK static uintptr_t measure_eleven_frames(void) {
    volatile int anchor = 0;
    return depth_probe(10, (uintptr_t)&anchor);
}

TEST(stack_grows_down_and_frames_cost_bytes) {
    const uintptr_t used = measure_eleven_frames();
    printf("11 frames used ~%lu bytes (~%lu per frame)\n", (unsigned long)used,
           (unsigned long)(used / 11u));
    CHECK(used >= 11u * 64u); /* each frame holds at least its 64-byte array */
    CHECK(used < 1024u * 1024u);
}
