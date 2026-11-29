#ifndef SPINLOCK_API_H
#define SPINLOCK_API_H
#include <stdbool.h>
#include <stdint.h>

void spin_lock(volatile uint32_t *lock);
bool spin_trylock(volatile uint32_t *lock);
void spin_unlock(volatile uint32_t *lock);

/* Provided (modelled by the test). */
uint32_t ldrex(volatile uint32_t *addr);
int strex(volatile uint32_t *addr, uint32_t value);
void clrex(void);
void store32(volatile uint32_t *addr, uint32_t value);
void cpu_dmb(void);
#endif
