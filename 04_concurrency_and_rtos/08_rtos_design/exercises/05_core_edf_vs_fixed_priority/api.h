#ifndef EDF_API_H
#define EDF_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char name;
    uint32_t c, t; /* ticks; implicit deadline (d = t) */
} task_t;

typedef enum { SCHED_FIXED_PRIORITY, SCHED_EDF } policy_t;

typedef struct {
    uint32_t misses;         /* jobs still unfinished at their deadline */
    uint32_t worst[8];       /* worst response time per task (of completed jobs) */
    uint32_t preemptions;    /* times a running job was replaced by another before finishing */
} sim_result_t;

/* Simulates `horizon` ticks from t = 0 with every task released at 0. Up to 8 tasks.
 *  - SCHED_FIXED_PRIORITY: tasks[0] has the highest priority.
 *  - SCHED_EDF: the ready job with the earliest absolute deadline runs; ties go to the lower
 *    task index.
 * A job that misses its deadline is counted and then dropped (its remaining work is abandoned
 * when the next job of the same task is released). timeline (horizon + 1 chars, may be NULL) gets
 * the running task's name per tick, or '.' when idle. */
sim_result_t simulate(const task_t *tasks, size_t n, policy_t policy, uint32_t horizon,
                      char *timeline);
#endif
