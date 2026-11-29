/*
 * debounce_methods.c - a mechanical contact bounces for 1-10 ms when it
 * closes or opens. Reading it directly sees several presses. Two standard
 * filters, both sampled from a periodic tick (1 ms here), never from the
 * GPIO edge interrupt (which would fire on every bounce):
 *
 *   counter / integrator: count consecutive samples that disagree with the
 *     current stable state; flip after N of them.
 *   shift register: shift each sample into a byte; the state is pressed
 *     when the byte is all ones, released when it's all zeros.
 *
 *   raw:    ____|‾|_|‾‾|_|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_|‾|________
 *   stable: _____________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_______   (5 ms of agreement)
 */
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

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
static const bool kRaw[] = {0, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0,
                            0, 0, 0, 0, 0};

TEST(both_filters_see_one_press) {
    counter_db_t c = {false, 0};
    uint8_t hist = 0;
    bool sr = false;
    int c_edges = 0, s_edges = 0, raw_edges = 0;
    bool c_prev = false, s_prev = false, r_prev = false;
    for (unsigned i = 0; i < sizeof kRaw / sizeof kRaw[0]; i++) {
        bool cv = counter_db(&c, kRaw[i], 5);
        bool sv = shift_db(&hist, &sr, kRaw[i]);
        c_edges += cv && !c_prev;
        s_edges += sv && !s_prev;
        raw_edges += kRaw[i] && !r_prev;
        c_prev = cv;
        s_prev = sv;
        r_prev = kRaw[i];
    }
    CHECK_EQ(raw_edges, 4); /* what an edge interrupt would count */
    CHECK_EQ(c_edges, 1);
    CHECK_EQ(s_edges, 1);
    CHECK(!c_prev && !s_prev); /* released at the end */
}
