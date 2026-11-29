#ifndef TICKET_API_H
#define TICKET_API_H
#include <stdatomic.h>
#include <stdbool.h>

/* A fair (FIFO) spinlock: take a ticket, wait until it's being served. */
typedef struct {
    atomic_uint next;    /* next ticket to hand out */
    atomic_uint serving; /* ticket currently allowed in */
} ticket_lock_t;

void ticket_init(ticket_lock_t *l);
void ticket_lock(ticket_lock_t *l);
bool ticket_trylock(ticket_lock_t *l); /* acquires only if nobody holds or waits; never spins */
void ticket_unlock(ticket_lock_t *l);
#endif
