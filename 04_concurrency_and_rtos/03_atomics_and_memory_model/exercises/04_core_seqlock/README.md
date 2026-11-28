# 04 · Core · A sequence lock for a pose estimate

**Type:** implement · **Time:** 30-40 min

The state estimator (one writer) updates the robot's pose at 1 kHz. Many readers (the
controller, telemetry, logging) need a **consistent** snapshot of x, y, yaw and the timestamp.
They must never block the writer and never see x from one update and y from the next. A
**seqlock** gives exactly that:

```
 writer:  seq++ (odd = write in progress) ; write fields ; seq++ (even = stable)
 reader:  do { s1 = seq (wait while odd) ; copy fields ; s2 = seq } while (s1 != s2)
```

```c
typedef struct { int32_t x_mm, y_mm, yaw_mrad; uint32_t stamp; } pose_t;
typedef struct {
    atomic_uint seq;
    atomic_int x_mm, y_mm, yaw_mrad;   /* fields are relaxed atomics: no data race even  */
    atomic_uint stamp;                 /* when a reader overlaps a write                  */
} seqlock_pose_t;

void seqlock_init(seqlock_pose_t *s);
void pose_write(seqlock_pose_t *s, const pose_t *p);   /* single writer only */
void pose_read(seqlock_pose_t *s, pose_t *out);        /* any number of readers, retries */
```

## Constraints (the memory-model details are the interview)
- Writer: load `seq` (relaxed), store `seq + 1` (relaxed), then `atomic_thread_fence(release)`,
  then the fields (relaxed), then store `seq + 2` with **release**.
- Reader: load `seq` with **acquire** (retry while odd), read the fields (relaxed), then
  `atomic_thread_fence(acquire)`, then load `seq` (relaxed) and retry if it changed.
- TSan-clean under `--preset tsan`.

<details><summary>Hint 1</summary>

Why must the fields be atomics? A reader *does* read while the writer writes, that's the design.
With plain fields that's a data race (UB), even though the retry discards the value.
</details>
<details><summary>Hint 2</summary>

The release fence after the first increment keeps the field stores from moving *before* the odd
`seq` store. The acquire fence keeps the field loads from moving *after* the second `seq` load.
</details>
<details><summary>Hint 3</summary>

Readers can starve if the writer writes continuously. That's fine for a periodic estimator. A
seqlock is not for write-heavy data.
</details>

## Follow-ups
- Seqlock vs reader-writer lock vs double buffering: latency, writer starvation, memory.
- How does the Linux kernel use seqlocks for `jiffies` and the timekeeping clock?
