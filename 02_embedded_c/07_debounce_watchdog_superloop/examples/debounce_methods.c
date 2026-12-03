/*
 * debounce_methods.c - two standard debounce filters, run on one bouncy button press
 *
 * A mechanical contact bounces for 1-10 ms when it closes or opens, so
 * reading it directly sees several presses. Two standard filters, both
 * sampled from a periodic tick (1 ms here), never from the GPIO edge
 * interrupt (which would fire on every bounce):
 *
 *   counter / integrator: count consecutive samples that disagree with the
 *     current stable state; flip after N of them.
 *   shift register: shift each sample into a byte; the state is pressed
 *     when the byte is all ones, released when it's all zeros.
 *
 *   raw:    ____|‾|_|‾‾|_|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_|‾|________
 *   stable: _____________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_______   (5 ms of agreement)
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g debounce_methods.c -o debounce_methods && ./debounce_methods
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    bool stable;
    uint8_t count;
} counter_db_t;

static bool counter_db(counter_db_t *d, bool raw, uint8_t n) {
    if (raw == d->stable) {
        d->count = 0;
    } else if (++d->count >= n) {
        d->stable = raw;
        d->count = 0;
    }
    return d->stable;
}

static bool shift_db(uint8_t *history, bool *state, bool raw) {
    *history = (uint8_t)((unsigned)*history << 1 | (raw ? 1u : 0u));
    if (*history == 0xFFu) {
        *state = true;
    } else if (*history == 0x00u) {
        *state = false;
    }
    return *state;
}

/* A press with bounces at both ends, sampled every 1 ms. */
static const bool kRaw[] = {0, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1,
                            1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};

int main(void) {
    counter_db_t c = {false, 0};
    uint8_t hist = 0;
    bool sr = false;
    int c_edges = 0, s_edges = 0, raw_edges = 0;
    bool c_prev = false, s_prev = false, r_prev = false;
    printf("ms  raw  counter  shift\n");
    for (unsigned i = 0; i < sizeof kRaw / sizeof kRaw[0]; i++) {
        bool cv = counter_db(&c, kRaw[i], 5);
        bool sv = shift_db(&hist, &sr, kRaw[i]);
        printf("%2u   %d      %d       %d\n", i, kRaw[i], cv, sv);
        c_edges += cv && !c_prev;
        s_edges += sv && !s_prev;
        raw_edges += kRaw[i] && !r_prev;
        c_prev = cv;
        s_prev = sv;
        r_prev = kRaw[i];
    }
    printf("presses seen: raw %d (what an edge interrupt would count), counter %d, shift %d\n",
           raw_edges, c_edges, s_edges);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   ms  raw  counter  shift
 *    0   0      0       0
 *    1   0      0       0
 *    2   1      0       0
 *    3   0      0       0
 *    4   1      0       0
 *    5   1      0       0
 *    6   0      0       0
 *    7   1      0       0
 *    8   1      0       0
 *    9   1      0       0
 *   10   1      0       0
 *   11   1      1       0
 *   12   1      1       0
 *   13   1      1       0
 *   14   1      1       1
 *   15   1      1       1
 *   16   1      1       1
 *   17   1      1       1
 *   18   1      1       1
 *   19   0      1       1
 *   20   1      1       1
 *   21   0      1       1
 *   22   0      1       1
 *   23   0      1       1
 *   24   0      1       1
 *   25   0      0       1
 *   26   0      0       1
 *   27   0      0       1
 *   28   0      0       0
 *   29   0      0       0
 *   presses seen: raw 4 (what an edge interrupt would count), counter 1, shift 1
 */
