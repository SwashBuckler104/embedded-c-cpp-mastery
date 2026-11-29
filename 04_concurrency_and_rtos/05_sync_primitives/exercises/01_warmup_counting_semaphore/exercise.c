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
    /* TODO */
    (void)s;
}

bool csem_trywait(csem_t *s) {
    /* TODO */
    (void)s;
    return false;
}

void csem_post(csem_t *s) {
    /* TODO */
    (void)s;
}

uint32_t csem_value(csem_t *s) {
    pthread_mutex_lock(&s->m);
    const uint32_t v = s->count;
    pthread_mutex_unlock(&s->m);
    return v;
}
