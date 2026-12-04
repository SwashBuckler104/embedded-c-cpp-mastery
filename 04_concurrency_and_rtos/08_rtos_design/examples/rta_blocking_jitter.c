/*
 * rta_blocking_jitter.c - response-time analysis with blocking, jitter and short deadlines
 *
 * Response-time analysis (RTA) computes the worst time from a task's release to its
 * finish. Real systems add three terms to the basic formula:
 *
 *   w   = C_i + B_i + sum over higher-priority j of ceil((w + J_j) / T_j) * C_j
 *   R_i = w + J_i                schedulable if R_i <= D_i
 *
 *   C, T  worst-case execution time and period
 *   B_i   blocking: the longest a LOWER-priority task can hold a resource task i needs
 *         (one critical section, with the priority ceiling protocol)
 *   J_j   release jitter: a task may start up to J late, so its releases can bunch up
 *   D_i   deadline, possibly shorter than the period (then give shorter deadlines higher
 *         priority: "deadline monotonic")
 *
 * w appears on both sides, so it is solved by iterating from w = C + B until it stops
 * changing. Interrupts are tasks too: each ISR gets its own entry at the top, with C = its
 * worst-case handler time and T = the minimum time between two interrupts. All times are in
 * microseconds.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g rta_blocking_jitter.c -o rta_blocking_jitter && ./rta_blocking_jitter
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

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

static void print_response(const char *name, const rt_task_t *tasks, size_t i,
                           const char *why) {
    const uint32_t r = response(tasks, i);
    if (r == UINT32_MAX) {
        printf("%-10s MISSES its deadline of %u us  (%s)\n", name, tasks[i].d, why);
    } else {
        printf("%-10s R = %5u us  (%s)\n", name, r, why);
    }
}

int main(void) {
    printf("--- 1. An ISR and three tasks, no blocking ---\n");
    const rt_task_t base[] = {
        {50, 1000, 1000, 0, 0},     /* UART RX ISR: 50 us, at most every 1 ms */
        {200, 1000, 1000, 0, 0},    /* 1 kHz attitude control */
        {1500, 5000, 5000, 0, 0},   /* 200 Hz navigation */
        {4000, 20000, 20000, 0, 0}, /* 50 Hz telemetry */
    };
    print_response("control", base, 1, "200 + one ISR of 50");
    print_response("navigation", base, 2, "1500 + 2 x (50 + 200)");
    print_response("telemetry", base, 3, "4000 -> 6500 -> 8750 -> 9250 -> 9500 -> 9500");

    printf("\n--- 2. Blocking from a lower-priority critical section ---\n");
    /* Telemetry holds the SPI bus mutex for up to 300 us; navigation uses the same bus. */
    rt_task_t blocked[4];
    for (size_t k = 0; k < 4; k++) {
        blocked[k] = base[k];
    }
    blocked[2].b = 300;
    print_response("navigation", blocked, 2, "1500 + 300 blocking + 3 x 250");

    printf("\n--- 3. Release jitter adds interference ---\n");
    /* Control is released from a 1 ms tick but may start up to 400 us late. */
    const rt_task_t jitter[] = {
        {300, 1000, 1000, 400, 0},
        {500, 4000, 2500, 0, 0}, /* deadline shorter than the period */
    };
    const rt_task_t no_jitter[] = {{300, 1000, 1000, 0, 0}, {500, 4000, 2500, 0, 0}};
    print_response("control", jitter, 0, "300 + its own 400 us of jitter");
    print_response("logger", jitter, 1, "500 + 2 x 300: the late release lands in w");
    print_response("logger", no_jitter, 1, "500 + 1 x 300 without jitter");

    printf("\n--- 4. A tight deadline is missed ---\n");
    const rt_task_t tight[] = {{300, 1000, 1000, 0, 0}, {1000, 4000, 1200, 0, 0}};
    print_response("logger", tight, 1, "1000 + 300 = 1300 after one step");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. An ISR and three tasks, no blocking ---
 *   control    R =   250 us  (200 + one ISR of 50)
 *   navigation R =  2000 us  (1500 + 2 x (50 + 200))
 *   telemetry  R =  9500 us  (4000 -> 6500 -> 8750 -> 9250 -> 9500 -> 9500)
 *
 *   --- 2. Blocking from a lower-priority critical section ---
 *   navigation R =  2550 us  (1500 + 300 blocking + 3 x 250)
 *
 *   --- 3. Release jitter adds interference ---
 *   control    R =   700 us  (300 + its own 400 us of jitter)
 *   logger     R =  1100 us  (500 + 2 x 300: the late release lands in w)
 *   logger     R =   800 us  (500 + 1 x 300 without jitter)
 *
 *   --- 4. A tight deadline is missed ---
 *   logger     MISSES its deadline of 1200 us  (1000 + 300 = 1300 after one step)
 */
