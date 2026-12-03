/*
 * Solution 05 - De-interleave a DMA scan buffer
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Start at in + ch and jump `channels` elements per frame. O(frames) time.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

size_t deinterleave(const int16_t *in, size_t frames, size_t channels, size_t ch, int16_t *out) {
    if (channels == 0 || ch >= channels) {
        return 0;
    }
    const int16_t *src = in + ch; /* channel ch in frame 0 */
    for (size_t f = 0; f < frames; f++) {
        out[f] = *src;
        if (f + 1 < frames) {
            src += channels; /* only step if another frame follows: never past the end */
        }
    }
    return frames;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static void check_value(long got, long want, const char *what) {
    const int ok = got == want;
    printf("%s  %-36s got %3ld, expected %3ld\n", ok ? "PASS" : "FAIL", what, got, want);
    if (!ok) {
        failures++;
    }
}

int main(void) {
    /* 4 frames x 3 channels. Channel 1 holds 20, 21, 22, 23. */
    static const int16_t in3[12] = {10, 20, 30, 11, 21, 31, 12, 22, 32, 13, 23, 33};
    int16_t out[5] = {0};
    check_value((long)deinterleave(in3, 4, 3, 1, out), 4, "3 channels, ch 1: count");
    check_value(out[0], 20, "3 channels, ch 1: first sample");
    check_value(out[3], 23, "3 channels, ch 1: last sample");
    deinterleave(in3, 4, 3, 2, out);
    check_value(out[2], 32, "3 channels, ch 2: third sample");

    /* Exact-size buffer: reading past the end makes ASan stop the program. */
    static const int16_t in4[20] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,
                                    10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    check_value((long)deinterleave(in4, 5, 4, 3, out), 5, "4 channels, last ch: count");
    check_value(out[4], 19, "4 channels, last ch: last sample");

    int16_t keep[2] = {77, 77};
    check_value((long)deinterleave(in3, 1, 2, 2, keep), 0, "ch >= channels returns 0");
    check_value((long)deinterleave(in3, 1, 0, 0, keep), 0, "channels == 0 returns 0");
    check_value(keep[0], 77, "invalid input writes nothing");

    check_value((long)deinterleave(in3, 0, 1, 0, out), 0, "0 frames returns 0");

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
