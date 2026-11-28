#define _POSIX_C_SOURCE 200809L
#include <sched.h>

#include "api.h"

void spin_init(spinlock_t *l) { atomic_flag_clear_explicit(&l->flag, memory_order_relaxed); }

void spin_lock(spinlock_t *l) {
    /* acquire: everything the previous owner wrote before unlocking is visible to us */
    while (atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire)) {
        sched_yield();
    }
}

bool spin_trylock(spinlock_t *l) {
    return !atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire);
}

void spin_unlock(spinlock_t *l) {
    /* release: our writes inside the critical section happen-before the next lock */
    atomic_flag_clear_explicit(&l->flag, memory_order_release);
}
