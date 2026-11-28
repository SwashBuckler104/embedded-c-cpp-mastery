#include <math.h>

#include "api.h"

double rm_utilisation(const rt_task_t *t, size_t n) {
    double u = 0.0;
    for (size_t i = 0; i < n; i++) {
        u += (double)t[i].wcet / (double)t[i].period;
    }
    return u;
}

double rm_bound(size_t n) {
    if (n == 0u) {
        return 1.0;
    }
    const double dn = (double)n;
    return dn * (pow(2.0, 1.0 / dn) - 1.0);
}

static void sort_by_period(rt_task_t *t, size_t n) { /* insertion sort: n <= 16 */
    for (size_t i = 1; i < n; i++) {
        const rt_task_t key = t[i];
        size_t j = i;
        while (j > 0u && t[j - 1u].period > key.period) {
            t[j] = t[j - 1u];
            j--;
        }
        t[j] = key;
    }
}

bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp) {
    sort_by_period(t, n);
    bool all_ok = true;
    for (size_t i = 0; i < n; i++) {
        uint64_t r = t[i].wcet;
        for (;;) {
            uint64_t next = t[i].wcet;
            for (size_t j = 0; j < i; j++) { /* interference from higher priorities */
                next += ((r + t[j].period - 1u) / t[j].period) * t[j].wcet;
            }
            if (next > t[i].period) {
                r = UINT64_MAX; /* misses its deadline */
                break;
            }
            if (next == r) {
                break; /* converged */
            }
            r = next;
        }
        if (r == UINT64_MAX) {
            resp[i] = UINT32_MAX;
            all_ok = false;
        } else {
            resp[i] = (uint32_t)r;
        }
    }
    return all_ok;
}
