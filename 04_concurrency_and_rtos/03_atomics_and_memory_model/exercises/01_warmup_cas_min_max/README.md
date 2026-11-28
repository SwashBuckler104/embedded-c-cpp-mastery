# 01 · Warm-up · Track a minimum and maximum with compare-and-swap

**Type:** implement · **Time:** 10-15 min

Several threads report loop-latency samples, and a monitor needs the worst (maximum) and best
(minimum) values seen. There's no atomic "max" instruction, so build one from
compare-and-swap.

```c
typedef struct { _Atomic int32_t min, max; } extremes_t;
void extremes_init(extremes_t *e);               /* min = INT32_MAX, max = INT32_MIN */
void extremes_record(extremes_t *e, int32_t v);  /* lock-free, any number of threads */
```

## Constraints
- C11 `atomic_compare_exchange_weak_explicit` loops. No locks.
- Don't write when the stored value is already better, which saves cache-line traffic.

<details><summary>Hint 1</summary>

Load `cur`. While `v > cur`, try to swap `cur` for `v`. On failure, CAS writes the fresh value
into `cur` and the loop re-checks.
</details>
<details><summary>Hint 2</summary>

`weak` may fail spuriously (LL/SC on ARM), and the loop absorbs that. Use relaxed ordering:
the value publishes no other data.
</details>
<details><summary>Hint 3</summary>

`while (v > cur && !atomic_compare_exchange_weak_explicit(&e->max, &cur, v, memory_order_relaxed, memory_order_relaxed)) {}`
</details>
