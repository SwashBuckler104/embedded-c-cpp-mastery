#include "api.h"

int cbarrier_init(cbarrier_t *b, uint32_t parties) {
    if (parties == 0) {
        return -1;
    }
    b->parties = parties;
    b->waiting = 0;
    b->generation = 0;
    if (pthread_mutex_init(&b->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&b->all_arrived, NULL) != 0) {
        pthread_mutex_destroy(&b->m);
        return -1;
    }
    return 0;
}

void cbarrier_destroy(cbarrier_t *b) {
    pthread_cond_destroy(&b->all_arrived);
    pthread_mutex_destroy(&b->m);
}

bool cbarrier_wait(cbarrier_t *b) {
    pthread_mutex_lock(&b->m);
    const uint32_t my_generation = b->generation;
    if (++b->waiting == b->parties) {
        /* Last to arrive: reset for the next phase BEFORE releasing anyone, so a fast thread
         * that comes straight back counts toward the new phase. */
        b->waiting = 0;
        b->generation++;
        pthread_mutex_unlock(&b->m);
        pthread_cond_broadcast(&b->all_arrived);
        return true;
    }
    /* Wait for the generation to change, not for "waiting == parties": by the time a slow
     * waiter wakes, the count may already belong to the next phase. */
    while (b->generation == my_generation) {
        pthread_cond_wait(&b->all_arrived, &b->m);
    }
    pthread_mutex_unlock(&b->m);
    return false;
}
