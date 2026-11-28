# 01 · Warm-up · An atomic event counter with read-and-clear

**Type:** implement · **Time:** 10 min

An interrupt (or another thread) counts events, and a reporting task periodically reads the
count **and resets it**, without losing any event that arrives in between.

```c
void     hits_record(void);          /* called concurrently from many contexts */
uint32_t hits_take(void);            /* returns the count since the last take, and resets it */
```

## Constraints
- C11 `<stdatomic.h>`. No locks.
- `hits_take` must be a single atomic step. A separate load and store would lose events that
  arrive between them.

<details><summary>Hint 1</summary>

`atomic_fetch_add_explicit(&s_hits, 1, memory_order_relaxed)` records an event.
</details>
<details><summary>Hint 2</summary>

`atomic_exchange(&s_hits, 0)` reads and resets in one indivisible operation.
</details>
<details><summary>Hint 3</summary>

Relaxed ordering suffices for a pure counter, because no other data is published with it.
</details>
