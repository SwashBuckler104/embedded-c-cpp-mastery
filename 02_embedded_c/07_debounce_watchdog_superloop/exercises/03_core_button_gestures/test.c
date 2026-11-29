#include "api.h"
#include "emb_test.h"

/* Drive the FSM from a script of edges; tick every 10 ms in between.
 * Records every gesture reported, in order. */
typedef struct {
    uint32_t t;
    int pressed; /* 1 press, 0 release, -1 end of script */
} step_t;

static int run(uint32_t t0, const step_t *script, gesture_t *out, int max) {
    gesture_fsm_t g;
    gesture_init(&g);
    int n = 0;
    uint32_t t = t0;
    for (const step_t *s = script;; s++) {
        uint32_t target = t0 + s->t;
        while (t != target) {
            t += 1u;
            if ((t - t0) % 10u == 0u) {
                gesture_t e = gesture_on_tick(&g, t);
                if (e != G_NONE && n < max) {
                    out[n++] = e;
                }
            }
        }
        if (s->pressed < 0) {
            break;
        }
        gesture_t e = gesture_on_edge(&g, s->pressed == 1, t);
        if (e != G_NONE && n < max) {
            out[n++] = e;
        }
    }
    return n;
}

TEST(single_click_is_reported_after_the_double_window) {
    const step_t s[] = {{100, 1}, {200, 0}, {1000, -1}};
    gesture_t out[4];
    CHECK_EQ(run(0, s, out, 4), 1);
    CHECK_EQ(out[0], G_CLICK);
}

TEST(double_click) {
    const step_t s[] = {{100, 1}, {180, 0}, {300, 1}, {380, 0}, {1500, -1}};
    gesture_t out[4];
    CHECK_EQ(run(0, s, out, 4), 1);
    CHECK_EQ(out[0], G_DOUBLE_CLICK);
}

TEST(two_slow_clicks_are_two_clicks) {
    const step_t s[] = {{100, 1}, {180, 0}, {600, 1}, {680, 0}, {1500, -1}};
    gesture_t out[4];
    CHECK_EQ(run(0, s, out, 4), 2);
    CHECK_EQ(out[0], G_CLICK);
    CHECK_EQ(out[1], G_CLICK);
}

TEST(long_press_fires_while_held_and_release_is_silent) {
    const step_t s[] = {{100, 1}, {2000, 0}, {3000, -1}};
    gesture_t out[4];
    CHECK_EQ(run(0, s, out, 4), 1);
    CHECK_EQ(out[0], G_LONG_PRESS);
}

TEST(second_press_held_long_is_a_long_press) {
    const step_t s[] = {{100, 1}, {150, 0}, {250, 1}, {1500, 0}, {2500, -1}};
    gesture_t out[4];
    CHECK_EQ(run(0, s, out, 4), 1);
    CHECK_EQ(out[0], G_LONG_PRESS);
}

TEST(works_across_the_millisecond_wrap) {
    const step_t s[] = {{100, 1}, {180, 0}, {300, 1}, {380, 0}, {1500, -1}};
    gesture_t out[4];
    CHECK_EQ(run(0xFFFFFF00u, s, out, 4), 1);
    CHECK_EQ(out[0], G_DOUBLE_CLICK);
}
