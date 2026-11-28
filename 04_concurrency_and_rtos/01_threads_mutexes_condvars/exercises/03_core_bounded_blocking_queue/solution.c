#include "api.h"

int bq_init(bqueue_t *q) {
    q->head = 0;
    q->count = 0;
    q->closed = false;
    if (pthread_mutex_init(&q->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&q->not_empty, NULL) != 0 || pthread_cond_init(&q->not_full, NULL) != 0) {
        return -1;
    }
    return 0;
}

void bq_destroy(bqueue_t *q) {
    pthread_cond_destroy(&q->not_full);
    pthread_cond_destroy(&q->not_empty);
    pthread_mutex_destroy(&q->m);
}

bool bq_push(bqueue_t *q, int32_t v) {
    pthread_mutex_lock(&q->m);
    while (q->count == BQ_CAP && !q->closed) {
        pthread_cond_wait(&q->not_full, &q->m);
    }
    if (q->closed) {
        pthread_mutex_unlock(&q->m);
        return false;
    }
    q->buf[(q->head + q->count) % BQ_CAP] = v;
    q->count++;
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->m);
    return true;
}

bool bq_pop(bqueue_t *q, int32_t *out) {
    pthread_mutex_lock(&q->m);
    while (q->count == 0 && !q->closed) {
        pthread_cond_wait(&q->not_empty, &q->m);
    }
    if (q->count == 0) { /* closed and drained */
        pthread_mutex_unlock(&q->m);
        return false;
    }
    *out = q->buf[q->head];
    q->head = (q->head + 1u) % BQ_CAP;
    q->count--;
    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->m);
    return true;
}

void bq_close(bqueue_t *q) {
    pthread_mutex_lock(&q->m);
    q->closed = true;
    pthread_cond_broadcast(&q->not_empty); /* wake ALL waiters, both sides */
    pthread_cond_broadcast(&q->not_full);
    pthread_mutex_unlock(&q->m);
}
