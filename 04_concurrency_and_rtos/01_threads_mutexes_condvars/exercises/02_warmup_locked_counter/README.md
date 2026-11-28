# 02 · Warm-up · A mutex-protected statistics counter

**Type:** implement · **Time:** 10 min

Several threads record events into one shared counter. Every operation must be thread-safe,
and `snapshot` must return a **consistent** pair, where `total` and `count` come from the same
moment.

```c
typedef struct { pthread_mutex_t lock; uint64_t count; int64_t total; } stat_counter_t;
int  stat_init(stat_counter_t *s);          /* 0 on success */
void stat_add(stat_counter_t *s, int32_t value);
void stat_snapshot(stat_counter_t *s, uint64_t *count, int64_t *total);
void stat_destroy(stat_counter_t *s);
```

## Constraints
- Run it under `--preset tsan`. The test hammers the counter from 4 threads.
- Hold the lock for as little time as possible: only the field updates.

<details><summary>Hint 1</summary>

`pthread_mutex_init(&s->lock, NULL)`, and `pthread_mutex_destroy` in `stat_destroy`.
</details>
<details><summary>Hint 2</summary>

Read both fields inside the *same* critical section in `snapshot`. Two separate lock/unlock
pairs can return a count and total that never existed together.
</details>
<details><summary>Hint 3</summary>

Why not two atomics instead? (Each one would be consistent on its own, but the pair wouldn't
be.)
</details>
