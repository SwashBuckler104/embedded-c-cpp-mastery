#include "api.h"

void spin_lock(volatile uint32_t *lock) {
    for (;;) {
        if (ldrex(lock) != 0u) {
            clrex(); /* held by someone else: drop the reservation and spin */
            continue;
        }
        if (strex(lock, 1u) == 0) {
            cpu_dmb(); /* acquire: the critical section starts after the lock is ours */
            return;
        }
        /* the reservation was lost (another access, an interrupt): try again */
    }
}

bool spin_trylock(volatile uint32_t *lock) {
    for (;;) {
        if (ldrex(lock) != 0u) {
            clrex();
            return false;
        }
        if (strex(lock, 1u) == 0) {
            cpu_dmb();
            return true;
        }
    }
}

void spin_unlock(volatile uint32_t *lock) {
    cpu_dmb(); /* release: everything in the critical section is done first */
    store32(lock, 0u);
}
