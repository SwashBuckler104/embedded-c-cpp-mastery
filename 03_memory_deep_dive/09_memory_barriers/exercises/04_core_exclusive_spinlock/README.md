# 04 · Core · A spinlock from LDREX/STREX, with its barriers

**Type:** implement · **Time:** 30 min

Armv7 has no single "test-and-set" instruction. Atomic read-modify-write is built from a pair:
`LDREX` loads a word and tells the **exclusive monitor** to watch it; `STREX` stores only if
nothing else touched that address in between (and no exception happened), returning 0 on success
and 1 if the store didn't happen. `CLREX` drops the reservation. A lock built from them also needs
barriers: after taking the lock, so the critical section's accesses can't be performed before it,
and before releasing it, so they're all complete before another core can take the lock.

```c
/* provided (modelled by the test) */
uint32_t ldrex(volatile uint32_t *addr);
int strex(volatile uint32_t *addr, uint32_t value);  /* 0: stored, 1: failed */
void clrex(void);
void store32(volatile uint32_t *addr, uint32_t value); /* a plain store */
void cpu_dmb(void);

/* yours: 0 = free, 1 = taken */
void spin_lock(volatile uint32_t *lock);
bool spin_trylock(volatile uint32_t *lock);  /* true if taken; false only if it was held */
void spin_unlock(volatile uint32_t *lock);
```

The test's model holds the lock on "another core" for a while, and has "interrupts" clear the
monitor between some `LDREX`/`STREX` pairs, so `STREX` fails spuriously. Rules it checks:

- never `STREX` a 1 into a lock you read as taken (that would "succeed" and break mutual
  exclusion); `CLREX` before trying again
- a failed `STREX` is not "the lock is taken": try again
- `DMB` after the successful `STREX` (acquire), and `DMB` before the releasing store

```sh
ctest --preset debug -L exercise -R exclusive_spinlock --output-on-failure
```

<details><summary>Hint 1</summary>

```
loop: v = ldrex(lock)
      if v != 0: clrex(); continue        (spin)
      if strex(lock, 1) != 0: continue    (lost the reservation: retry)
      dmb(); return
```
</details>
<details><summary>Hint 2</summary>

On a real target, a spinning core would also use `WFE` and the unlocking core `SEV`, to save power
while waiting. C11's `atomic_compare_exchange_weak` compiles to exactly this LDREX/STREX loop.
</details>
