/*
 * Exercise 03 - core (30-40 min) - Click, double-click and long-press from one button
 *
 * One button, three commands: a click cycles the flight mode, a double-click arms the camera
 * trigger, and a long press (held 800 ms) starts calibration. Build the state machine that
 * turns debounced edges and the passage of time into gestures.
 *
 *     typedef enum { G_NONE, G_CLICK, G_DOUBLE_CLICK, G_LONG_PRESS } gesture_t;
 *
 *     void      gesture_init(gesture_fsm_t *g);
 *     // debounced edges
 *     gesture_t gesture_on_edge(gesture_fsm_t *g, bool pressed, uint32_t now_ms);
 *     // called every few ms
 *     gesture_t gesture_on_tick(gesture_fsm_t *g, uint32_t now_ms);
 *
 * RULES (TIMES IN MS, USE WRAP-SAFE `NOW - T` COMPARISONS)
 *   - Long press: the button has been held for LONG_MS (800). Reported by gesture_on_tick while
 *     it's still held. The release that follows reports nothing.
 *   - Click: a press shorter than LONG_MS, released, and no new press within DOUBLE_MS (300) of
 *     the release. Reported by gesture_on_tick once DOUBLE_MS has passed since the release.
 *   - Double-click: a second press within DOUBLE_MS of the first release, released before
 *     LONG_MS. Reported by gesture_on_edge on the second release. If the second press is held
 *     until LONG_MS, that's a long press instead (and no click).
 *
 *   IDLE --press--> PRESSED --release (<800 ms)--> WAIT_SECOND --300 ms--> CLICK, IDLE
 *                    |                                 |
 *                    +--held 800 ms--> LONG            +--press--> PRESSED2
 *                                       |                            |
 *                             release --> IDLE                       +--release--> DOUBLE, IDLE
 *                                                                    |
 *                                                                    +--held 800 ms--> LONG
 *
 *   CLICK, DOUBLE and LONG are the gestures that get reported.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define LONG_MS 800u
#define DOUBLE_MS 300u
typedef enum { G_NONE, G_CLICK, G_DOUBLE_CLICK, G_LONG_PRESS } gesture_t;
typedef enum { GS_IDLE, GS_PRESSED, GS_WAIT_SECOND, GS_PRESSED2, GS_LONG } gesture_state_t;
typedef struct {
    gesture_state_t state;
    uint32_t t; /* start of the current press, or time of the first release */
} gesture_fsm_t;

/* ===================== YOUR CODE ===================== */

void gesture_init(gesture_fsm_t *g) {
    g->state = GS_IDLE;
    g->t = 0;
}

gesture_t gesture_on_edge(gesture_fsm_t *g, bool pressed, uint32_t now_ms) {
    /* TODO: every release is a click */
    (void)g;
    (void)now_ms;
    return pressed ? G_NONE : G_CLICK;
}

gesture_t gesture_on_tick(gesture_fsm_t *g, uint32_t now_ms) {
    /* TODO */
    (void)g;
    (void)now_ms;
    return G_NONE;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run_test(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_single_click_is_reported_after_the_double_window(void) {
    const step_t s[] = {{100, 1}, {200, 0}, {1000, -1}};
    gesture_t out[4];
    check_eq((uintmax_t)run(0, s, out, 4), 1, __LINE__);
    check_eq((uintmax_t)out[0], (uintmax_t)G_CLICK, __LINE__);
}

static void test_double_click(void) {
    const step_t s[] = {{100, 1}, {180, 0}, {300, 1}, {380, 0}, {1500, -1}};
    gesture_t out[4];
    check_eq((uintmax_t)run(0, s, out, 4), 1, __LINE__);
    check_eq((uintmax_t)out[0], (uintmax_t)G_DOUBLE_CLICK, __LINE__);
}

static void test_two_slow_clicks_are_two_clicks(void) {
    const step_t s[] = {{100, 1}, {180, 0}, {600, 1}, {680, 0}, {1500, -1}};
    gesture_t out[4];
    check_eq((uintmax_t)run(0, s, out, 4), 2, __LINE__);
    check_eq((uintmax_t)out[0], (uintmax_t)G_CLICK, __LINE__);
    check_eq((uintmax_t)out[1], (uintmax_t)G_CLICK, __LINE__);
}

static void test_long_press_fires_while_held_and_release_is_silent(void) {
    const step_t s[] = {{100, 1}, {2000, 0}, {3000, -1}};
    gesture_t out[4];
    check_eq((uintmax_t)run(0, s, out, 4), 1, __LINE__);
    check_eq((uintmax_t)out[0], (uintmax_t)G_LONG_PRESS, __LINE__);
}

static void test_second_press_held_long_is_a_long_press(void) {
    const step_t s[] = {{100, 1}, {150, 0}, {250, 1}, {1500, 0}, {2500, -1}};
    gesture_t out[4];
    check_eq((uintmax_t)run(0, s, out, 4), 1, __LINE__);
    check_eq((uintmax_t)out[0], (uintmax_t)G_LONG_PRESS, __LINE__);
}

static void test_works_across_the_millisecond_wrap(void) {
    const step_t s[] = {{100, 1}, {180, 0}, {300, 1}, {380, 0}, {1500, -1}};
    gesture_t out[4];
    check_eq((uintmax_t)run(0xFFFFFF00u, s, out, 4), 1, __LINE__);
    check_eq((uintmax_t)out[0], (uintmax_t)G_DOUBLE_CLICK, __LINE__);
}

int main(void) {
    run_test("single click is reported after the double window",
             test_single_click_is_reported_after_the_double_window);
    run_test("double click", test_double_click);
    run_test("two slow clicks are two clicks", test_two_slow_clicks_are_two_clicks);
    run_test("long press fires while held and release is silent",
             test_long_press_fires_while_held_and_release_is_silent);
    run_test("second press held long is a long press", test_second_press_held_long_is_a_long_press);
    run_test("works across the millisecond wrap", test_works_across_the_millisecond_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Keep an explicit enum state plus one timestamp (when the current press started, or when the
 *    first release happened).
 *
 * 2. Make each handler a switch (g->state), so every (state, event) pair is decided deliberately.
 *
 * 3. In WAIT_SECOND the tick handler checks now - t_release >= DOUBLE_MS. In PRESSED and PRESSED2
 *    it checks now - t_press >= LONG_MS.
 */
