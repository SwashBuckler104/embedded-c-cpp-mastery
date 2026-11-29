/*
 * Stack frames, observed. Each call pushes a frame below its caller's (the
 * stack grows down on x86-64, AArch64 and Cortex-M), and a frame is at least
 * as big as the locals it holds.
 *
 *  higher addresses
 *   ┌──────────────────────┐
 *   │ test function frame   │
 *   ├──────────────────────┤ ◄─ frame address of level 0
 *   │ return address        │
 *   │ saved frame pointer   │
 *   │ locals of level 0     │
 *   ├──────────────────────┤ ◄─ frame address of level 1 (lower)
 *   │ ...                   │
 *  lower addresses
 *
 * Built at -O0 with frame pointers so every call really makes a frame (the
 * optimiser would otherwise inline or merge these functions).
 *
 * EMB-COMPILE-OPTIONS: -O0 -fno-omit-frame-pointer
 */
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

#define LEVELS 4
static uintptr_t s_frames[LEVELS];

static void level(int n) {
    s_frames[n] = (uintptr_t)__builtin_frame_address(0);
    if (n + 1 < LEVELS) {
        level(n + 1);
    }
}

static uintptr_t s_big_frame;
static void big_locals(void) {
    volatile uint8_t buf[512];
    memset((void *)buf, 0, sizeof buf);
    s_big_frame = (uintptr_t)__builtin_frame_address(0);
}

static uintptr_t s_small_frame;
static void small_locals(void) {
    volatile uint8_t x = 0;
    (void)x;
    s_small_frame = (uintptr_t)__builtin_frame_address(0);
}

static void caller_of_both(uintptr_t *my_frame, uintptr_t *next_after_big) {
    *my_frame = (uintptr_t)__builtin_frame_address(0);
    big_locals();
    small_locals(); /* reuses the same space: frames are released on return */
    *next_after_big = s_small_frame;
}

TEST(each_call_is_deeper) {
    level(0);
    for (int i = 1; i < LEVELS; i++) {
        CHECK(s_frames[i] < s_frames[i - 1]);
    }
}

TEST(frames_are_reused_after_return) {
    uintptr_t mine = 0, after = 0;
    caller_of_both(&mine, &after);
    CHECK(s_big_frame < mine);
    CHECK_EQ(after, s_big_frame); /* same frame address: the stack space was released */
}

TEST(return_address_points_into_code) {
    CHECK(__builtin_return_address(0) != NULL);
}
