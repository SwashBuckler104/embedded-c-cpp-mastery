# 02 · Warm-up · An overwriting history buffer

**Type:** implement · **Time:** 10-15 min

A fault log or "last N samples" buffer must never refuse new data: when full, the **oldest**
entry is overwritten. After a crash, the buffer holds the most recent history, which is exactly
what you want to dump.

```c
#define HIST_CAP 8u
typedef struct { int32_t buf[HIST_CAP]; uint32_t head; uint32_t count; } history_t;
void   hist_init(history_t *h);
void   hist_push(history_t *h, int32_t v);                 /* overwrites the oldest when full */
size_t hist_count(const history_t *h);                     /* min(pushes, HIST_CAP) */
/* Copy the entries oldest -> newest into out (room for HIST_CAP); returns how many. */
size_t hist_snapshot(const history_t *h, int32_t *out);
```

<details><summary>Hint 1</summary>

Always write at `head % HIST_CAP` and increment `head`. Saturate `count` at `HIST_CAP`.
</details>
<details><summary>Hint 2</summary>

The oldest entry is at `(head - count) % HIST_CAP`.
</details>
<details><summary>Hint 3</summary>

Copy `count` entries starting at the oldest index, wrapping with `% HIST_CAP`.
</details>
