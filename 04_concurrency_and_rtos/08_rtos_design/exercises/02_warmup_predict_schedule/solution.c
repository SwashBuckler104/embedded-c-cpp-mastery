/*
 * Solution 02 - Predict the schedule
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *   ticks 0-14: FNNFLNFNLFNNF..
 *
 *   tick  0: F  all released; F has the highest priority
 *   tick  1: N  F is done; N (2 ticks of work) is next
 *   tick  2: N  N finishes its first job
 *   tick  3: F  F's second job is released; it outranks L, which still waits
 *   tick  4: L  L finally gets the CPU
 *   tick  5: N  N's second job is released and preempts L
 *   tick  6: F  F's third job preempts N
 *   tick  7: N  N finishes its second job
 *   tick  8: L  L finishes: its response time is 9 ticks (0 to the end of 8)
 *   tick  9: F
 *   tick 10: N  N's third job
 *   tick 11: N
 *   tick 12: F
 *   tick 13: .  idle
 *   tick 14: .  idle
 *
 * Utilisation is 1/3 + 2/5 + 2/15 = 13/15, so 2 of the 15 ticks in the
 * hyperperiod are slack.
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
