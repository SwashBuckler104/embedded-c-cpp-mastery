#include "api.h"

/* Insertion sort: stable, allocation-free, and the task count is small. */
void dm_sort(rt_task_t *tasks, size_t n) {
    for (size_t i = 1; i < n; i++) {
        const rt_task_t key = tasks[i];
        size_t k = i;
        while (k > 0 && tasks[k - 1].d > key.d) {
            tasks[k] = tasks[k - 1];
            k--;
        }
        tasks[k] = key;
    }
}

static uint64_t ceil_div(uint64_t a, uint64_t b) { return (a + b - 1u) / b; }

bool rta_analyse(const isr_t *isrs, size_t n_isr, const rt_task_t *tasks, size_t n, uint32_t cs,
                 uint32_t *resp) {
    bool all_ok = true;
    for (size_t i = 0; i < n; i++) {
        const rt_task_t *me = &tasks[i];
        const uint64_t own = (uint64_t)me->c + 2u * cs + me->b;
        uint64_t w = own;
        resp[i] = UINT32_MAX;
        for (;;) {
            uint64_t next = own;
            for (size_t k = 0; k < n_isr; k++) {
                next += ceil_div(w, isrs[k].t) * isrs[k].c;
            }
            for (size_t k = 0; k < i; k++) {
                next += ceil_div(w + tasks[k].j, tasks[k].t) * ((uint64_t)tasks[k].c + 2u * cs);
            }
            if (next + me->j > me->d) {
                all_ok = false; /* w only grows: once past the deadline, it stays past */
                break;
            }
            if (next == w) {
                resp[i] = (uint32_t)(w + me->j);
                break;
            }
            w = next;
        }
    }
    return all_ok;
}
