#ifndef EVENT_API_H
#define EVENT_API_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

/* An auto-reset event: event_set() wakes one waiter, or is remembered until the next wait if
 * nobody is waiting yet. Several sets before a wait collapse into one (like a binary semaphore). */
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t cv;
    bool signalled;
} event_t;

int event_init(event_t *e);
void event_destroy(event_t *e);
void event_set(event_t *e);
/* Waits until the event is set or `timeout_ms` passes. Returns true (and clears the event) if it
 * was set, false on timeout. */
bool event_wait_for(event_t *e, uint32_t timeout_ms);
#endif
