# 06 · Interview · Is this task set schedulable? Rate-monotonic analysis

**Type:** implement · **Time:** 30-40 min

"Here are three periodic tasks with their worst-case execution times. Will they meet their
deadlines on a fixed-priority RTOS?" Answer it two ways:

1. **Liu & Layland utilisation bound** (sufficient, not necessary): with rate-monotonic priorities
   (shorter period = higher priority) and deadline = period, `n` tasks are schedulable if
   `U = Σ Cᵢ/Tᵢ ≤ n (2^(1/n) − 1)`. That's 1.0 for 1 task, about 0.828 for 2, 0.780 for 3, and
   tends to ln 2 ≈ 0.693.
2. **Response-time analysis** (exact for this model): for task *i*, iterate
   `Rᵢ = Cᵢ + Σ_{j higher priority} ⌈Rᵢ / Tⱼ⌉ · Cⱼ`, starting from `Rᵢ = Cᵢ`, until it converges
   (schedulable if `Rᵢ ≤ Tᵢ`) or exceeds `Tᵢ` (not schedulable).

```c
typedef struct { uint32_t period; uint32_t wcet; } rt_task_t;   /* same time unit, deadline = period */

/* Total utilisation. */
double rm_utilisation(const rt_task_t *t, size_t n);
/* Liu & Layland bound for n tasks. */
double rm_bound(size_t n);
/* Sort by period ascending (RM priority order), then compute each task's worst-case response
 * time into resp[] (in the sorted order; UINT32_MAX if it misses its deadline).
 * Returns true if every task meets its deadline. n <= 16. */
bool rm_response_times(rt_task_t *t, size_t n, uint32_t *resp);
```

<details><summary>Hint 1</summary>

`rm_bound(n) = n * (pow(2.0, 1.0 / n) - 1.0)`.
</details>
<details><summary>Hint 2</summary>

Integer ceiling: `(a + b - 1) / b`. Iterate until `R` stops changing. It increases
monotonically, so stop as soon as `R > Tᵢ`.
</details>
<details><summary>Hint 3</summary>

A task set can fail the utilisation test and still pass RTA. The test includes one, so don't
short-circuit on the bound.
</details>

## Follow-ups
- What breaks the model? Blocking on shared resources (add a blocking term `Bᵢ`, bounded by
  priority inheritance or ceiling), jitter, ISRs (treat them as the highest-priority tasks), and
  context-switch overhead.
- Why is rate-monotonic optimal among fixed-priority schemes for implicit deadlines, and what
  does EDF achieve instead (U ≤ 1)?
