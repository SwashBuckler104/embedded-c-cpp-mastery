/*
 * Response-time analysis with the terms real systems add:
 *
 *   w = C_i + B_i + sum over higher-priority j of ceil((w + J_j) / T_j) * C_j
 *   R_i = w + J_i          schedulable if R_i <= D_i
 *
 *   B_i  blocking: the longest time a LOWER-priority task can hold a resource i
 *        needs (bounded to one critical section by the priority ceiling protocol)
 *   J_j  release jitter: a task released by a tick or a polled event may start up
 *        to J late, so its releases can bunch up and interfere more
 *   D_i  deadline, which may be shorter than the period (then assign priorities
 *        deadline-monotonically: shorter deadline, higher priority)
 *
 * Interrupts are tasks too: give each ISR its own entry at the top, with C = its
 * worst-case handler time and T = its minimum inter-arrival time.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    uint32_t c, t, d, j, b; /* microseconds */
} rt_task_t;

/* Returns R_i, or UINT32_MAX if it exceeds D_i. tasks[] in priority order. */
static uint32_t response(const rt_task_t *tasks, size_t i) {
    const rt_task_t *me = &tasks[i];
    uint32_t w = me->c + me->b;
    for (;;) {
        uint32_t next = me->c + me->b;
        for (size_t k = 0; k < i; k++) {
            next += (w + tasks[k].j + tasks[k].t - 1) / tasks[k].t * tasks[k].c;
        }
        if (next + me->j > me->d) {
            return UINT32_MAX;
        }
        if (next == w) {
            return w + me->j;
        }
        w = next;
    }
}

TEST(isr_and_three_tasks_without_blocking) {
    const rt_task_t set[] = {
        {50, 1000, 1000, 0, 0},     /* UART RX ISR: 50 us, at most every 1 ms */
        {200, 1000, 1000, 0, 0},    /* 1 kHz attitude control */
        {1500, 5000, 5000, 0, 0},   /* 200 Hz navigation */
        {4000, 20000, 20000, 0, 0}, /* 50 Hz telemetry */
    };
    CHECK_EQ(response(set, 1), 250u);
    CHECK_EQ(response(set, 2), 2000u); /* 1500 + 2 * (50 + 200) */
    /* 4000 -> 6500 -> 8750 -> 9250 -> 9500 -> 9500: well under 20 ms */
    CHECK_EQ(response(set, 3), 9500u);
}

TEST(blocking_from_a_lower_priority_critical_section) {
    /* Telemetry holds the SPI bus mutex for up to 300 us, and navigation uses the same bus:
     * navigation can wait for one whole telemetry critical section. */
    const rt_task_t set[] = {
        {50, 1000, 1000, 0, 0},
        {200, 1000, 1000, 0, 0},
        {1500, 5000, 5000, 0, 300},
        {4000, 20000, 20000, 0, 0},
    };
    CHECK_EQ(response(set, 2), 2550u); /* 1500 + 300 + 3 * 250 */
}

TEST(release_jitter_adds_interference) {
    /* The control task is released from a 1 ms tick but may start up to 400 us late. */
    const rt_task_t set[] = {
        {300, 1000, 1000, 400, 0},
        {500, 4000, 2500, 0, 0}, /* D < T */
    };
    CHECK_EQ(response(set, 0), 700u); /* its own jitter counts in its response */
    /* w = 500 + ceil((w + 400) / 1000) * 300: 800 -> 1100 -> 1100 */
    CHECK_EQ(response(set, 1), 1100u);
    /* without jitter: w = 500 + ceil(w / 1000) * 300: 800 -> 800 */
    const rt_task_t no_jitter[] = {{300, 1000, 1000, 0, 0}, {500, 4000, 2500, 0, 0}};
    CHECK_EQ(response(no_jitter, 1), 800u);
}

TEST(a_tight_deadline_is_missed) {
    const rt_task_t set[] = {{300, 1000, 1000, 0, 0}, {1000, 4000, 1200, 0, 0}};
    CHECK_EQ(response(set, 1), UINT32_MAX); /* 1300 after one step: past 1200 */
}
