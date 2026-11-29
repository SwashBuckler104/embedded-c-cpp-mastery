#include "api.h"

void dm_sort(rt_task_t *tasks, size_t n) {
    /* TODO */
    (void)tasks;
    (void)n;
}

bool rta_analyse(const isr_t *isrs, size_t n_isr, const rt_task_t *tasks, size_t n, uint32_t cs,
                 uint32_t *resp) {
    /* TODO */
    (void)isrs;
    (void)n_isr;
    (void)tasks;
    (void)cs;
    for (size_t i = 0; i < n; i++) {
        resp[i] = 0;
    }
    return false;
}
