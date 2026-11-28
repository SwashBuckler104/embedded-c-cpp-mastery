#ifndef LOCKED_COUNTER_API_H
#define LOCKED_COUNTER_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdint.h>
typedef struct {
    pthread_mutex_t lock;
    uint64_t count;
    int64_t total;
} stat_counter_t;
int stat_init(stat_counter_t *s);
void stat_add(stat_counter_t *s, int32_t value);
void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total);
void stat_destroy(stat_counter_t *s);
#endif
