# 03 · Core · A bounded blocking queue with condition variables

**Type:** implement · **Time:** 30-40 min

The producer-consumer queue between a sensor-reading thread and a processing thread, on
embedded Linux (Jetson, Raspberry Pi) or any POSIX RTOS. Producers block while it's full, and
consumers block while it's empty. `close` lets everyone shut down cleanly.

```c
#define BQ_CAP 8
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t not_empty, not_full;
    int32_t buf[BQ_CAP];
    size_t head, count;
    bool closed;
} bqueue_t;

int  bq_init(bqueue_t *q);                 /* 0 on success */
void bq_destroy(bqueue_t *q);
bool bq_push(bqueue_t *q, int32_t v);      /* blocks while full; false once closed */
bool bq_pop(bqueue_t *q, int32_t *out);    /* blocks while empty; false when closed AND drained */
void bq_close(bqueue_t *q);                /* wakes every waiter */
```

## Constraints
- `while (!predicate) pthread_cond_wait(...)`. Never use `if`: spurious wakeups are allowed,
  and another thread may consume the item first.
- After `close`, consumers still drain the remaining items before `bq_pop` returns false.
- TSan-clean. Run with `--preset tsan`.

<details><summary>Hint 1</summary>

Push waits on `not_full` while `count == BQ_CAP && !closed`, writes at
`(head + count) % BQ_CAP`, then signals `not_empty`.
</details>
<details><summary>Hint 2</summary>

Pop waits on `not_empty` while `count == 0 && !closed`. If `count == 0` after the wait, the
queue is closed and drained: return false.
</details>
<details><summary>Hint 3</summary>

`close` sets the flag under the lock and **broadcasts** both condition variables. Signal would
wake only one waiter, and the others would sleep forever.
</details>

## Follow-ups
- Signal inside or outside the critical section? (Both are correct. Outside can avoid waking a
  thread only for it to block on the mutex. Inside is simpler to reason about.)
- What changes in an ISR → task version? (The ISR can't block or take a mutex: use a lock-free
  SPSC ring, see `04_lock_free_queues`, or an RTOS queue with `FromISR`.)
