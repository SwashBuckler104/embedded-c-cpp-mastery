# 02 · Warm-up · A test-and-set spinlock

**Type:** implement · **Time:** 15 min

The simplest lock: one `atomic_flag`. `test_and_set` atomically sets it and returns the old
value. If the old value was clear, you own the lock. Spinlocks protect very short critical
sections between **cores** (an SMP kernel, a multicore DSP, a shared mailbox between Cortex-A
and Cortex-M).

```c
typedef struct { atomic_flag flag; } spinlock_t;
void spin_init(spinlock_t *l);
void spin_lock(spinlock_t *l);
bool spin_trylock(spinlock_t *l);   /* true if acquired, never blocks */
void spin_unlock(spinlock_t *l);
```

## Constraints
- Lock with **acquire** ordering and unlock with **release** ordering, so data written inside
  the critical section is visible to the next owner. The test protects a plain (non-atomic)
  counter with your lock, and TSan verifies the ordering.
- Spin politely: `sched_yield()` (on bare metal, a `WFE`/pause hint) inside the wait loop.

<details><summary>Hint 1</summary>

`while (atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire)) sched_yield();`
</details>
<details><summary>Hint 2</summary>

`atomic_flag_clear_explicit(&l->flag, memory_order_release)` unlocks.
</details>
<details><summary>Hint 3</summary>

Initialise with `ATOMIC_FLAG_INIT`, or clear it in `spin_init`.
</details>

## Follow-ups
- Why is a spinlock pointless (or harmful) on a single-core MCU? (The holder can't run while you
  spin. Disable interrupts instead.)
- Test-and-test-and-set: why spin on a plain load before attempting the RMW? (It reduces
  cache-line ping-pong between cores.)
- Why must RTOS tasks never spin-wait on a lower-priority task? (With strict priority scheduling
  the lower task never runs.)
