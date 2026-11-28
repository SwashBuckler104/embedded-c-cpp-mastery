#include "api.h"

void spin_init(spinlock_t *l) { atomic_flag_clear(&l->flag); }

void spin_lock(spinlock_t *l) { (void)l; /* TODO */ }

bool spin_trylock(spinlock_t *l) {
    (void)l;
    return true; /* TODO */
}

void spin_unlock(spinlock_t *l) { (void)l; /* TODO */ }
