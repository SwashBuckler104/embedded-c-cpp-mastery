#include "api.h"

int stat_init(stat_counter_t *s) {
    s->count = 0;
    s->total = 0;
    return pthread_mutex_init(&s->lock, NULL);
}

void stat_add(stat_counter_t *s, int32_t value) {
    pthread_mutex_lock(&s->lock);
    s->count++;
    s->total += value;
    pthread_mutex_unlock(&s->lock);
}

void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total) {
    pthread_mutex_lock(&s->lock); /* both fields from the same instant */
    *count = s->count;
    *total = s->total;
    pthread_mutex_unlock(&s->lock);
}

void stat_destroy(stat_counter_t *s) { pthread_mutex_destroy(&s->lock); }
