#include "api.h"

void extremes_init(extremes_t *e) {
    atomic_init(&e->min, INT32_MAX);
    atomic_init(&e->max, INT32_MIN);
}

void extremes_record(extremes_t *e, int32_t v) {
    int32_t cur = atomic_load_explicit(&e->max, memory_order_relaxed);
    while (v > cur && !atomic_compare_exchange_weak_explicit(&e->max, &cur, v,
                                                             memory_order_relaxed,
                                                             memory_order_relaxed)) {
        /* cur now holds the latest value; the condition re-checks it */
    }
    cur = atomic_load_explicit(&e->min, memory_order_relaxed);
    while (v < cur && !atomic_compare_exchange_weak_explicit(&e->min, &cur, v,
                                                             memory_order_relaxed,
                                                             memory_order_relaxed)) {
    }
}
