#include "api.h"

void spin_lock(volatile uint32_t *lock) {
    /* TODO: this ignores the value it read and has no barrier */
    while (true) {
        (void)ldrex(lock);
        if (strex(lock, 1u) == 0) {
            return;
        }
    }
}

bool spin_trylock(volatile uint32_t *lock) {
    /* TODO */
    (void)ldrex(lock);
    return strex(lock, 1u) == 0;
}

void spin_unlock(volatile uint32_t *lock) {
    /* TODO */
    store32(lock, 0u);
}
