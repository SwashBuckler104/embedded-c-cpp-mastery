#ifndef BQUEUE_API_H
#define BQUEUE_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define BQ_CAP 8
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t not_empty, not_full;
    int32_t buf[BQ_CAP];
    size_t head, count;
    bool closed;
} bqueue_t;
int bq_init(bqueue_t *q);
void bq_destroy(bqueue_t *q);
bool bq_push(bqueue_t *q, int32_t v);
bool bq_pop(bqueue_t *q, int32_t *out);
void bq_close(bqueue_t *q);
#endif
