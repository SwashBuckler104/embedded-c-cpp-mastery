# 01 · Warm-up · Parallel maximum with pthreads

**Type:** implement · **Time:** 10-15 min

Find the maximum of an array using `nthreads` POSIX threads. Each thread scans its own slice
and writes its result into its own slot. The main thread combines the slots after joining.

```c
/* n >= 1, 1 <= nthreads <= 16. Returns the maximum value. */
int32_t parallel_max(const int32_t *data, size_t n, unsigned nthreads);
```

## Constraints
- `pthread_create`/`pthread_join`. No shared variable written by more than one thread.
- Slices must cover every element exactly once, including when `n` isn't divisible by
  `nthreads`, and when `nthreads > n` (some slices are then empty).

<details><summary>Hint 1</summary>

Slice `t` is `[t * n / T, (t + 1) * n / T)`. That formula distributes the remainder and handles
empty slices.
</details>
<details><summary>Hint 2</summary>

Pass each thread a pointer to its own struct `{data, begin, end, result, has_result}`.
</details>
<details><summary>Hint 3</summary>

`pthread_join` is a synchronisation point. After it returns, the thread's writes to its struct
are visible without a lock.
</details>
