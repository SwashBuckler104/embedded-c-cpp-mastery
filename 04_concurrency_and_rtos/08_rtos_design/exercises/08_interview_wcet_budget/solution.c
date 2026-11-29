#include <stdbool.h>

#include "api.h"

enum { MAX_TASKS = 16 };

static bool schedulable(const task_t *set, size_t n) {
    for (size_t i = 0; i < n; i++) {
        uint64_t w = set[i].c;
        for (;;) {
            uint64_t next = set[i].c;
            for (size_t k = 0; k < i; k++) {
                next += (w + set[k].t - 1u) / set[k].t * set[k].c;
            }
            if (next > set[i].d) {
                return false;
            }
            if (next == w) {
                break;
            }
            w = next;
        }
    }
    return true;
}

uint32_t max_new_task_wcet(const task_t *tasks, size_t n, uint32_t t, uint32_t d) {
    if (n >= MAX_TASKS) {
        return 0;
    }
    /* Build the combined set once; only the new task's c changes during the search. */
    task_t set[MAX_TASKS];
    size_t pos = 0;
    while (pos < n && tasks[pos].d <= d) {
        pos++;
    }
    for (size_t i = 0; i < pos; i++) {
        set[i] = tasks[i];
    }
    set[pos] = (task_t){0, t, d};
    for (size_t i = pos; i < n; i++) {
        set[i + 1] = tasks[i];
    }

    /* Schedulability is monotonic in c (more work never helps anyone), so binary search the
     * largest c in [0, d] that passes. Invariant: lo passes, hi + 1 fails (or is out of range). */
    uint32_t lo = 0, hi = d;
    while (lo < hi) {
        const uint32_t mid = lo + (hi - lo + 1u) / 2u;
        set[pos].c = mid;
        if (schedulable(set, n + 1)) {
            lo = mid;
        } else {
            hi = mid - 1u;
        }
    }
    return lo;
}
