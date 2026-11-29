#include "api.h"

sim_result_t simulate(const task_t *tasks, size_t n, policy_t policy, uint32_t horizon,
                      char *timeline) {
    sim_result_t r = {0, {0}, 0};
    /* TODO */
    (void)tasks;
    (void)n;
    (void)policy;
    (void)horizon;
    if (timeline != NULL) {
        timeline[0] = '\0';
    }
    return r;
}
