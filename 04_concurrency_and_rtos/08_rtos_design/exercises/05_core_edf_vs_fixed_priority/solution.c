#include "api.h"

enum { MAX_TASKS = 8 };

sim_result_t simulate(const task_t *tasks, size_t n, policy_t policy, uint32_t horizon,
                      char *timeline) {
    sim_result_t r = {0, {0}, 0};
    uint32_t left[MAX_TASKS] = {0};     /* remaining work of the current job */
    uint32_t release[MAX_TASKS] = {0};  /* release time of the current job */
    size_t prev = n;                    /* task that ran in the previous tick */
    if (n > MAX_TASKS) {
        n = MAX_TASKS;
    }

    for (uint32_t t = 0; t < horizon; t++) {
        /* Was the job that ran last tick unfinished? (Check before releases: a new job of the
         * same task is a different job.) */
        bool prev_pending = prev < n && left[prev] > 0;
        for (size_t i = 0; i < n; i++) {
            if (t % tasks[i].t == 0) {
                if (left[i] > 0) {
                    r.misses++; /* the old job reached its deadline unfinished: drop it */
                    if (i == prev) {
                        prev_pending = false; /* dropped, not preempted */
                    }
                }
                left[i] = tasks[i].c;
                release[i] = t;
            }
        }

        size_t run = n;
        for (size_t i = 0; i < n; i++) {
            if (left[i] == 0) {
                continue;
            }
            if (run == n) {
                run = i;
            } else if (policy == SCHED_EDF &&
                       release[i] + tasks[i].t < release[run] + tasks[run].t) {
                run = i; /* strictly earlier deadline; ties keep the lower index */
            }
            if (policy == SCHED_FIXED_PRIORITY) {
                break; /* the first ready task is the highest priority */
            }
        }

        if (prev_pending && run != prev) {
            r.preemptions++;
        }
        if (timeline != NULL) {
            timeline[t] = run < n ? tasks[run].name : '.';
        }
        if (run < n && --left[run] == 0) {
            const uint32_t resp = t + 1 - release[run];
            if (resp > r.worst[run]) {
                r.worst[run] = resp;
            }
        }
        prev = run;
    }
    if (timeline != NULL) {
        timeline[horizon] = '\0';
    }
    return r;
}
