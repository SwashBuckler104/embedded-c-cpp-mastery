#include "api.h"

double rm_utilisation(const rt_task_t *t, size_t n) {
    (void)t;
    (void)n;
    return 0.0; /* TODO */
}

double rm_bound(size_t n) {
    (void)n;
    return 0.0; /* TODO */
}

bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp) {
    (void)t;
    (void)n;
    (void)resp;
    return false; /* TODO */
}
