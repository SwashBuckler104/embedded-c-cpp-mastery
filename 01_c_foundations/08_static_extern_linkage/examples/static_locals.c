/*
 * static_locals.c - a `static` local has static storage duration: it lives in
 * .data/.bss for the whole program, is initialised once (before main, from a
 * constant expression), and keeps its value between calls. Its NAME is still
 * only visible inside the function (no linkage).
 */
#include <stdint.h>

#include "emb_test.h"

static uint32_t call_count(void) {
    static uint32_t n; /* zero-initialised once, in .bss */
    return ++n;
}

static uint32_t auto_count(void) {
    uint32_t n = 0; /* on the stack, re-created on every call */
    return ++n;
}

/* A classic embedded use: remember the previous sample for edge detection. */
static int rising_edge(int level) {
    static int prev; /* 0 at start-up */
    const int edge = (level != 0) && (prev == 0);
    prev = level;
    return edge;
}

TEST(static_local_persists) {
    CHECK_EQ(call_count(), 1);
    CHECK_EQ(call_count(), 2);
    CHECK_EQ(auto_count(), 1);
    CHECK_EQ(auto_count(), 1);
}

TEST(edge_detector_keeps_state) {
    const int levels[] = {0, 1, 1, 0, 1};
    const int expect[] = {0, 1, 0, 0, 1};
    for (int i = 0; i < 5; i++) {
        CHECK_EQ(rising_edge(levels[i]), expect[i]);
    }
}
