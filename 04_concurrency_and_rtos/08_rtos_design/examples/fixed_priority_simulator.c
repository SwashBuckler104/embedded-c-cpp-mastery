/*
 * fixed_priority_simulator.c - a fixed-priority scheduler, simulated one tick at a time
 *
 * Every task is released at t = 0 together (the "critical instant", the worst case for
 * fixed priorities). Each tick, the highest-priority task with work left runs. The worst
 * response time the simulation sees equals what response-time analysis (RTA) predicts:
 * for this model the analysis is exact.
 *
 *   task  C  T     t: 0 1 2 3 4 5 6 7 8 9 10 11      C = worst-case execution time
 *   A     1  4        A B B C A C B B A C .  .       T = period (and deadline), ticks
 *   B     2  6                                       A runs at 0, 4, 8; B at 1-2, 6-7
 *   C     3  12                                      C finishes at tick 10: response 10
 *
 *   U = 1/4 + 2/6 + 3/12 = 0.833, above the Liu and Layland bound for 3 tasks (0.780),
 *   yet every deadline is met: the bound is sufficient, not necessary.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g fixed_priority_simulator.c -o fixed_priority_simulator && ./fixed_priority_simulator
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char name;
    uint32_t wcet, period; /* ticks; deadline = period */
} task_t;

enum { MAX_TASKS = 8 };

/* tasks[] in priority order, index 0 highest. Writes the timeline (one char per tick, '.' for
 * idle) if timeline != NULL, and the worst response time per task. Returns false on a miss. */
static bool simulate(const task_t *tasks, size_t n, uint32_t horizon, char *timeline,
                     uint32_t *worst) {
    uint32_t left[MAX_TASKS] = {0}, released_at[MAX_TASKS] = {0};
    bool ok = true;
    for (size_t i = 0; i < n; i++) {
        worst[i] = 0;
    }
    for (uint32_t t = 0; t < horizon; t++) {
        for (size_t i = 0; i < n; i++) {
            if (t % tasks[i].period == 0) {
                if (left[i] > 0) {
                    ok = false; /* previous job still running at its deadline */
                }
                left[i] = tasks[i].wcet;
                released_at[i] = t;
            }
        }
        size_t run = n;
        for (size_t i = 0; i < n; i++) {
            if (left[i] > 0) {
                run = i; /* highest-priority ready task */
                break;
            }
        }
        if (timeline != NULL) {
            timeline[t] = run < n ? tasks[run].name : '.';
        }
        if (run < n && --left[run] == 0) {
            const uint32_t r = t + 1 - released_at[run];
            if (r > worst[run]) {
                worst[run] = r;
            }
        }
    }
    if (timeline != NULL) {
        timeline[horizon] = '\0';
    }
    return ok;
}

/* Response-time analysis: R = C + sum over higher-priority j of ceil(R / Tj) * Cj. */
static uint32_t rta(const task_t *tasks, size_t i) {
    uint32_t r = tasks[i].wcet;
    for (;;) {
        uint32_t next = tasks[i].wcet;
        for (size_t j = 0; j < i; j++) {
            next += (r + tasks[j].period - 1) / tasks[j].period * tasks[j].wcet;
        }
        if (next == r || next > tasks[i].period) {
            return next;
        }
        r = next;
    }
}

int main(void) {
    printf("--- 1. The timeline from the critical instant ---\n");
    const task_t set1[] = {{'A', 1, 4}, {'B', 2, 6}, {'C', 3, 12}};
    char timeline[13];
    uint32_t worst1[3];
    const bool ok1 = simulate(set1, 3, 12, timeline, worst1);
    printf("ticks 0-11: %s  (A highest priority, '.' = idle)\n", timeline);
    printf("all deadlines met: %s, C's response time = %u ticks\n", ok1 ? "yes" : "no",
           worst1[2]);

    printf("\n--- 2. Simulation and response-time analysis agree ---\n");
    const task_t set2[] = {{'a', 2, 10}, {'b', 3, 15}, {'c', 5, 30}, {'d', 4, 60}};
    uint32_t worst2[4];
    const bool ok2 = simulate(set2, 4, 60, NULL, worst2); /* 60 = one hyperperiod (LCM) */
    printf("all deadlines met over one hyperperiod: %s\n", ok2 ? "yes" : "no");
    for (size_t i = 0; i < 4; i++) {
        printf("task %c: simulated worst %2u, RTA %2u\n", set2[i].name, worst2[i],
               rta(set2, i));
    }

    printf("\n--- 3. A set that misses a deadline ---\n");
    const task_t set3[] = {{'A', 2, 4}, {'B', 3, 6}};
    uint32_t worst3[2];
    const bool ok3 = simulate(set3, 2, 12, NULL, worst3);
    printf("all deadlines met: %s  (U = 2/4 + 3/6 = 1.0)\n", ok3 ? "yes" : "no");
    printf("RTA for B = %u > deadline 6  (the analysis predicts the miss)\n", rta(set3, 1));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The timeline from the critical instant ---
 *   ticks 0-11: ABBCACBBAC..  (A highest priority, '.' = idle)
 *   all deadlines met: yes, C's response time = 10 ticks
 *
 *   --- 2. Simulation and response-time analysis agree ---
 *   all deadlines met over one hyperperiod: yes
 *   task a: simulated worst  2, RTA  2
 *   task b: simulated worst  5, RTA  5
 *   task c: simulated worst 10, RTA 10
 *   task d: simulated worst 19, RTA 19
 *
 *   --- 3. A set that misses a deadline ---
 *   all deadlines met: no  (U = 2/4 + 3/6 = 1.0)
 *   RTA for B = 7 > deadline 6  (the analysis predicts the miss)
 */
