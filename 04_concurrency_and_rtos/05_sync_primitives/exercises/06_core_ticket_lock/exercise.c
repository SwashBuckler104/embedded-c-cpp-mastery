#include <sched.h>

#include "api.h"

void ticket_init(ticket_lock_t *l) {
    atomic_init(&l->next, 0u);
    atomic_init(&l->serving, 0u);
}

void ticket_lock(ticket_lock_t *l) {
    /* TODO */
    (void)l;
}

bool ticket_trylock(ticket_lock_t *l) {
    /* TODO */
    (void)l;
    return false;
}

void ticket_unlock(ticket_lock_t *l) {
    /* TODO */
    (void)l;
}
