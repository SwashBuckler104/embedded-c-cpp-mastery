#include "api.h"

int rw_init(rwlock_t *l) {
    l->active_readers = 0;
    l->waiting_writers = 0;
    l->writer_active = false;
    if (pthread_mutex_init(&l->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&l->readers_ok, NULL) != 0) {
        pthread_mutex_destroy(&l->m);
        return -1;
    }
    if (pthread_cond_init(&l->writer_ok, NULL) != 0) {
        pthread_cond_destroy(&l->readers_ok);
        pthread_mutex_destroy(&l->m);
        return -1;
    }
    return 0;
}

void rw_destroy(rwlock_t *l) {
    pthread_cond_destroy(&l->writer_ok);
    pthread_cond_destroy(&l->readers_ok);
    pthread_mutex_destroy(&l->m);
}

uint32_t rw_waiting_writers(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    const uint32_t n = l->waiting_writers;
    pthread_mutex_unlock(&l->m);
    return n;
}

/* Writer preference: a reader may enter only if no writer is active AND none is waiting. */

void rw_rdlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    while (l->writer_active || l->waiting_writers > 0) {
        pthread_cond_wait(&l->readers_ok, &l->m);
    }
    l->active_readers++;
    pthread_mutex_unlock(&l->m);
}

bool rw_tryrdlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    const bool ok = !l->writer_active && l->waiting_writers == 0;
    if (ok) {
        l->active_readers++;
    }
    pthread_mutex_unlock(&l->m);
    return ok;
}

void rw_rdunlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    if (--l->active_readers == 0 && l->waiting_writers > 0) {
        pthread_cond_signal(&l->writer_ok); /* the last reader out lets one writer in */
    }
    pthread_mutex_unlock(&l->m);
}

void rw_wrlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    l->waiting_writers++; /* from now on, new readers queue behind this writer */
    while (l->writer_active || l->active_readers > 0) {
        pthread_cond_wait(&l->writer_ok, &l->m);
    }
    l->waiting_writers--;
    l->writer_active = true;
    pthread_mutex_unlock(&l->m);
}

bool rw_trywrlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    const bool ok = !l->writer_active && l->active_readers == 0;
    if (ok) {
        l->writer_active = true;
    }
    pthread_mutex_unlock(&l->m);
    return ok;
}

void rw_wrunlock(rwlock_t *l) {
    pthread_mutex_lock(&l->m);
    l->writer_active = false;
    if (l->waiting_writers > 0) {
        pthread_cond_signal(&l->writer_ok); /* writers first */
    } else {
        pthread_cond_broadcast(&l->readers_ok); /* all readers may enter together */
    }
    pthread_mutex_unlock(&l->m);
}
