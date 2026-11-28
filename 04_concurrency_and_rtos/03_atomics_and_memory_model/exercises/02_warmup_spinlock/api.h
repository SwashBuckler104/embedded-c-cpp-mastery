#ifndef SPINLOCK_API_H
#define SPINLOCK_API_H
#include <stdatomic.h>
#include <stdbool.h>
typedef struct {
    atomic_flag flag;
} spinlock_t;
void spin_init(spinlock_t *l);
void spin_lock(spinlock_t *l);
bool spin_trylock(spinlock_t *l);
void spin_unlock(spinlock_t *l);
#endif
