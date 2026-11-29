#ifndef CSEM_API_H
#define CSEM_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t available;
    uint32_t count; /* permits available */
} csem_t;

int csem_init(csem_t *s, uint32_t initial); /* 0 on success */
void csem_destroy(csem_t *s);
void csem_wait(csem_t *s);     /* take a permit, blocking while there are none */
bool csem_trywait(csem_t *s);  /* take a permit if one is available; never blocks */
void csem_post(csem_t *s);     /* return a permit and wake one waiter */
uint32_t csem_value(csem_t *s);
#endif
