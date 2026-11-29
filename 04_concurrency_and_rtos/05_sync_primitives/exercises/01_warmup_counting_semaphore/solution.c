#include "api.h"

int csem_init(csem_t *s, uint32_t initial) {
    s->count = initial;
    if (pthread_mutex_init(&s->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&s->available, NULL) != 0) {
        pthread_mutex_destroy(&s->m);
        return -1;
    }
    return 0;
}

void csem_destroy(csem_t *s) {
    pthread_cond_destroy(&s->available);
    pthread_mutex_destroy(&s->m);
}

void csem_wait(csem_t *s) {
    pthread_mutex_lock(&s->m);
    while (s->count == 0) { /* a loop: spurious wakeups, and another thread may take it first */
        pthread_cond_wait(&s->available, &s->m);
    }
    s->count--;
    pthread_mutex_unlock(&s->m);
}

bool csem_trywait(csem_t *s) {
    pthread_mutex_lock(&s->m);
    const bool ok = s->count > 0;
    if (ok) {
        s->count--;
    }
    pthread_mutex_unlock(&s->m);
    return ok;
}

void csem_post(csem_t *s) {
    pthread_mutex_lock(&s->m);
    s->count++;
    pthread_mutex_unlock(&s->m);
    pthread_cond_signal(&s->available); /* one permit, so one waiter can proceed */
}

uint32_t csem_value(csem_t *s) {
    pthread_mutex_lock(&s->m);
    const uint32_t v = s->count;
    pthread_mutex_unlock(&s->m);
    return v;
}
