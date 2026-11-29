# 01 · Warm-up · An opaque software-timer module

**Type:** implement · **Time:** 20 min

Complete a software-timer module whose callers only ever see a `swtimer_t *`. The struct is
defined in [`exercise.c`](exercise.c), so no caller can touch a timer's fields. Instances come from
a fixed pool of `SWTIMER_POOL` slots: no heap, and the RAM cost is visible in the map file.

```c
typedef struct swtimer swtimer_t;        /* opaque */
typedef void (*swtimer_cb_t)(void *ctx);

/* A periodic timer firing every period_ms (> 0) with ctx, or NULL if the arguments are invalid
 * (period 0, NULL callback) or the pool is full. */
swtimer_t *swtimer_create(uint32_t period_ms, swtimer_cb_t cb, void *ctx);

/* 0 on success; -1 if t is NULL, isn't a handle from this module's pool, or was already
 * destroyed. A bad handle must never corrupt the pool. */
int swtimer_destroy(swtimer_t *t);

/* Advance time by elapsed_ms (called from the main loop with the time since the last call).
 * Every live timer fires once for each whole period that has completed: a 10 ms timer advanced by
 * 25 ms fires twice and carries the remaining 5 ms over. */
void swtimer_advance(uint32_t elapsed_ms);

unsigned swtimer_live_count(void);
```

```sh
ctest --preset debug -L exercise -R opaque_timer --output-on-failure
```

<details><summary>Hint 1</summary>

To check that a handle belongs to the pool, compare it for equality with `&s_pool[i]` for each
`i`. Relational comparisons (`<`, `>=`) between pointers into different objects are undefined.
</details>
<details><summary>Hint 2</summary>

Keep, per timer, the time accumulated since it last fired. In `swtimer_advance`, add the elapsed
time and fire while the accumulated time is at least one period, subtracting the period each time.
</details>
