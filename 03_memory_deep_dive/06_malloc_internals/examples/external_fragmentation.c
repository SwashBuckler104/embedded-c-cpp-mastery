/*
 * external_fragmentation.c - free memory you can't use: external fragmentation
 *
 * A simulated 64 KB heap in 1 KB units. Fill it with 2 KB objects, then free
 * every other one. Half the heap is free, yet no request above 2 KB can be
 * satisfied, because no free hole is bigger than 2 KB:
 *
 *   unit:  0  2  4  6  8 ...                               62
 *         [..][##][..][##][..][##] ... [..][##]    .. free, ## in use
 *
 * This is how a long-running device with a general-purpose heap fails after
 * days, not minutes.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g external_fragmentation.c -o external_fragmentation && ./external_fragmentation
 */
#include <stdbool.h>
#include <stdio.h>

enum { UNITS = 64 };
static bool s_used[UNITS];

/* First fit on the unit map: the first run of n free units, or -1. */
static int alloc_units(int n) {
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

static int free_total(void) {
    int total = 0;
    for (int i = 0; i < UNITS; i++) {
        total += s_used[i] ? 0 : 1;
    }
    return total;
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

int main(void) {
    printf("--- 1. Fill the heap with 2 KB objects ---\n");
    int objs[UNITS / 2];
    for (int i = 0; i < UNITS / 2; i++) {
        objs[i] = alloc_units(2);
    }
    printf("free: %d KB of %d KB\n", free_total(), UNITS);

    printf("\n--- 2. Free every other object ---\n");
    for (int i = 0; i < UNITS / 2; i += 2) {
        free_units(objs[i], 2);
    }
    printf("free: %d KB of %d KB, largest contiguous hole: %d KB\n", free_total(), UNITS,
           largest_free_run());

    printf("\n--- 3. A 3 KB request fails with 32 KB free ---\n");
    printf("alloc_units(3) = %d  (-1: no hole is big enough)\n", alloc_units(3));
    printf("alloc_units(2) = %d  (a 2 KB request still fits the first hole)\n",
           alloc_units(2));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Fill the heap with 2 KB objects ---
 *   free: 0 KB of 64 KB
 *
 *   --- 2. Free every other object ---
 *   free: 32 KB of 64 KB, largest contiguous hole: 2 KB
 *
 *   --- 3. A 3 KB request fails with 32 KB free ---
 *   alloc_units(3) = -1  (-1: no hole is big enough)
 *   alloc_units(2) = 0  (a 2 KB request still fits the first hole)
 */
