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
    (void)q;
    (void)v;
    return false; /* TODO */
}

bool bq_pop(bqueue_t *q, int32_t *out) {
    (void)q;
    (void)out;
    return false; /* TODO */
}

void bq_close(bqueue_t *q) { (void)q; /* TODO */ }
