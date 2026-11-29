# 06 · Core · A fair spinlock: the ticket lock

**Type:** implement · **Time:** 25 min

A test-and-set spinlock ([03/02](../../../03_atomics_and_memory_model/exercises/02_warmup_spinlock/README.md))
is unfair: whichever core happens to win the race gets the lock, and one core can be starved. A
**ticket lock** works like a bakery queue: take a number, wait until it's called. Many
multicore kernels have used it for exactly this reason.

```
  next:    5   ── fetch_add ──► you get ticket 5, next becomes 6
  serving: 3   ── you spin until serving == 5;  unlock: serving++
```

```c
typedef struct { atomic_uint next, serving; } ticket_lock_t;
void ticket_lock(ticket_lock_t *l);
bool ticket_trylock(ticket_lock_t *l);   /* only if free (next == serving); never spins */
void ticket_unlock(ticket_lock_t *l);
```

Implement them in [`exercise.c`](exercise.c), with the weakest memory orders that are correct.

```sh
ctest --preset tsan -L exercise -R ticket_lock --output-on-failure
```

**Follow-ups:**
1. Why can't `ticket_trylock` just do `fetch_add` and give the ticket back if it's not served?
2. What happens to a ticket lock if the thread holding the next ticket is preempted (or the core
   is taken by a higher-priority task)?

<details><summary>Hint 1</summary>

`ticket_lock`: `my = fetch_add(&next, 1)`, then spin with acquire loads until `serving == my`.
`ticket_unlock`: `serving + 1` with a release store.
</details>
<details><summary>Hint 2</summary>

`ticket_trylock`: read `serving`, then `compare_exchange(&next, serving, serving + 1)`. It
succeeds only if nobody holds or waits for the lock.
</details>
<details><summary>Answers to the follow-ups</summary>

1. A ticket can't be returned: others may already have taken later tickets, and the lock would
   wait forever for a ticket nobody will release.
2. Everyone behind it waits, even if the lock is free: FIFO fairness makes the lock as slow as its
   slowest waiter. That's one more reason to use spinlocks only for short sections, with
   preemption or interrupts disabled while holding them, as kernels do.
</details>
