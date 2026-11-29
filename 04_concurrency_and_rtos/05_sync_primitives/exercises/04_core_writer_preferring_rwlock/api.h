#ifndef RWLOCK_API_H
#define RWLOCK_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t readers_ok, writer_ok;
    uint32_t active_readers;
    uint32_t waiting_writers;
    bool writer_active;
} rwlock_t;

int rw_init(rwlock_t *l);
void rw_destroy(rwlock_t *l);
void rw_rdlock(rwlock_t *l);
bool rw_tryrdlock(rwlock_t *l);
void rw_rdunlock(rwlock_t *l);
void rw_wrlock(rwlock_t *l);
bool rw_trywrlock(rwlock_t *l);
void rw_wrunlock(rwlock_t *l);
uint32_t rw_waiting_writers(rwlock_t *l); /* for tests and diagnostics */
#endif
