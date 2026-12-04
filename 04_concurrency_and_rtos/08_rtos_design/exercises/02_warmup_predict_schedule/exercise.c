/*
 * Exercise 02 - warm-up (10 min) - Predict the schedule
 *
 * TASK
 *   Three periodic tasks run on a fixed-priority preemptive RTOS with
 *   rate-monotonic priorities (shorter period, higher priority). All three
 *   are released together at t = 0, and each job is released at the start of
 *   its period. This tick-driven simulator prints which task runs in each
 *   tick, or '.' when the CPU is idle.
 *
 *     Task   C (ticks)   T (ticks)   Role
 *     L      2           15          logger
 *     F      1           3           flight control
 *     N      2           5           navigation
 *
 *   Do NOT run it yet. Write down the 15 characters it prints for ticks 0 to
 *   14 on the GUESS line. Then answer for yourself: what is L's response
 *   time, and how much slack is left in the hyperperiod? Then build, run,
 *   and compare.
 *
 * GUESS (15 characters):
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answer, worked through tick by tick.
 */
#include <stdint.h>
#include <stdio.h>

typedef struct {
    char name;
    /* C: execution time per job, T: period, both in ticks */
    uint32_t c, t;
} task_t;

int main(void) {
    /* rate-monotonic priority order: the shortest period first */
    const task_t set[] = {{'F', 1, 3}, {'N', 2, 5}, {'L', 2, 15}};
    uint32_t left[3] = {0, 0, 0};
    char timeline[16];
    for (uint32_t t = 0; t < 15; t++) {
        /* release every job whose period starts at this tick */
        for (int i = 0; i < 3; i++) {
            if (t % set[i].t == 0) {
                left[i] = set[i].c;
            }
        }
        /* run the highest-priority task that still has work */
        int run = -1;
        for (int i = 0; i < 3; i++) {
            if (left[i] > 0) {
                run = i;
                break;
            }
        }
        timeline[t] = run < 0 ? '.' : set[run].name;
        if (run >= 0) {
            left[run]--;
        }
    }
    timeline[15] = '\0';
    printf("ticks 0-14: %s\n", timeline);
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Order by priority first: F (T = 3), then N (T = 5), then L (T = 15). At
 *    each tick, release any job whose period starts, then run the
 *    highest-priority task with work left.
 *
 * 2. F runs at ticks 0, 3, 6, 9 and 12 no matter what. N's second job is
 *    released at tick 5, its third at tick 10.
 */
