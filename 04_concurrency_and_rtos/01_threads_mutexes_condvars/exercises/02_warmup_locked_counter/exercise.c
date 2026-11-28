#include "api.h"

int stat_init(stat_counter_t *s) {
    s->count = 0;
    s->total = 0;
    return pthread_mutex_init(&s->lock, NULL);
}

void stat_add(stat_counter_t *s, int32_t value) {
    s->count++; /* TODO: unprotected read-modify-write */
    s->total += value;
}

void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total) {
    *count = s->count; /* TODO */
    *total = s->total;
}

void stat_destroy(stat_counter_t *s) { pthread_mutex_destroy(&s->lock); }
