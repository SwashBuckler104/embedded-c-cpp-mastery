#include "api.h"

void extremes_init(extremes_t *e) {
    atomic_init(&e->min, INT32_MAX);
    atomic_init(&e->max, INT32_MIN);
}

void extremes_record(extremes_t *e, int32_t v) {
    /* TODO: check-then-store is not atomic: another thread can store in between */
    if (v > atomic_load(&e->max)) {
        atomic_store(&e->max, v);
    }
    if (v < atomic_load(&e->min)) {
        atomic_store(&e->min, v);
    }
}
