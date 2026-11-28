/*
 * external_fragmentation.c - free memory that can't be used. A simulated
 * 64 KB heap in 1 KB units: fill it with 2 KB objects, free every other one.
 * Half the heap is free, yet no request above 2 KB can be satisfied, because
 * no two free units are adjacent. This is how a long-running device with a
 * general-purpose heap fails after days, not minutes.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

enum { UNITS = 64 };
static bool s_used[UNITS];

static int alloc_units(int n) { /* first fit on a unit bitmap */
    for (int start = 0; start + n <= UNITS; start++) {
        bool ok = true;
        for (int k = 0; k < n && ok; k++) {
            ok = !s_used[start + k];
        }
        if (ok) {
            for (int k = 0; k < n; k++) {
                s_used[start + k] = true;
            }
            return start;
        }
    }
    return -1;
}

static void free_units(int start, int n) {
    for (int k = 0; k < n; k++) {
        s_used[start + k] = false;
    }
}

static int largest_free_run(void) {
    int best = 0;
    int run = 0;
    for (int i = 0; i < UNITS; i++) {
        run = s_used[i] ? 0 : run + 1;
        best = run > best ? run : best;
    }
    return best;
}

TEST(half_free_but_unusable) {
    int objs[UNITS / 2];
    for (int i = 0; i < UNITS / 2; i++) {
        objs[i] = alloc_units(2);
        REQUIRE(objs[i] >= 0);
    }
    for (int i = 0; i < UNITS / 2; i += 2) {
        free_units(objs[i], 2);
    }
    int free_total = 0;
    for (int i = 0; i < UNITS; i++) {
        free_total += s_used[i] ? 0 : 1;
    }
    printf("free: %d KB of %d KB, largest contiguous: %d KB\n", free_total, UNITS,
           largest_free_run());
    CHECK_EQ(free_total, 32);
    CHECK_EQ(largest_free_run(), 2);
    CHECK_EQ(alloc_units(3), -1); /* a 3 KB request fails with 32 KB free */
}
