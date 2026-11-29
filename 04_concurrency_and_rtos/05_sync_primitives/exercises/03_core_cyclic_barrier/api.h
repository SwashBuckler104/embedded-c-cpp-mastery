#ifndef CBARRIER_API_H
#define CBARRIER_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t all_arrived;
    uint32_t parties;    /* threads per phase */
    uint32_t waiting;    /* arrived in the current phase */
    uint32_t generation; /* phase number: lets waiters tell "my phase finished" from a spurious wakeup */
} cbarrier_t;

int cbarrier_init(cbarrier_t *b, uint32_t parties); /* 0 on success; parties >= 1 */
void cbarrier_destroy(cbarrier_t *b);
/* Blocks until `parties` threads have called it in this phase, then releases them all and
 * starts the next phase. Returns true in exactly one thread per phase (the last to arrive),
 * which can do per-phase work such as combining results. */
bool cbarrier_wait(cbarrier_t *b);
#endif
