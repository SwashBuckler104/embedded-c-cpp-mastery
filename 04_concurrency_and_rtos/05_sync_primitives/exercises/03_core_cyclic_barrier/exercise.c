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
    /* TODO */
    (void)b;
    return false;
}
