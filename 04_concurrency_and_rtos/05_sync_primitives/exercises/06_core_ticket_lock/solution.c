#include <sched.h>

#include "api.h"

void ticket_init(ticket_lock_t *l) {
    atomic_init(&l->next, 0u);
    atomic_init(&l->serving, 0u);
}

void ticket_lock(ticket_lock_t *l) {
    /* Taking a ticket only needs atomicity: the ordering comes from the acquire load below. */
    const unsigned my = atomic_fetch_add_explicit(&l->next, 1u, memory_order_relaxed);
    while (atomic_load_explicit(&l->serving, memory_order_acquire) != my) {
        sched_yield(); /* on bare metal: a WFE or pause hint */
    }
}

bool ticket_trylock(ticket_lock_t *l) {
    /* Free means next == serving. Claim the ticket only if that's still true at the CAS. */
    unsigned s = atomic_load_explicit(&l->serving, memory_order_acquire);
    unsigned expected = s;
    return atomic_compare_exchange_strong_explicit(&l->next, &expected, s + 1u,
                                                   memory_order_acquire, memory_order_relaxed);
}

void ticket_unlock(ticket_lock_t *l) {
    /* Only the holder writes serving, so a plain load + release store is enough (no RMW). Unsigned
     * wraparound keeps the comparison correct after 2^32 acquisitions. */
    const unsigned s = atomic_load_explicit(&l->serving, memory_order_relaxed);
    atomic_store_explicit(&l->serving, s + 1u, memory_order_release);
}
