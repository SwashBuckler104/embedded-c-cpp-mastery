# 08 · Interview · How much CPU can the new feature have?

**Type:** implement · **Time:** 30-40 min

"We want to add obstacle detection at 100 Hz to the flight controller. How much execution time
can it have without breaking anything?" The answer isn't `1 − U`: the new task delays every
lower-priority task, and its own response depends on the ones above it. **Sensitivity analysis**
answers it properly:

1. place the new task at its deadline-monotonic position
2. find the largest WCET for which every task, old and new, still passes response-time analysis

Schedulability can only get worse as the new task's WCET grows, so binary search works.

```c
typedef struct { uint32_t c, t, d; } task_t;
uint32_t max_new_task_wcet(const task_t *tasks, size_t n, uint32_t t, uint32_t d);
```

Implement it in [`exercise.c`](exercise.c). The test compares with a brute-force search.

```sh
ctest --preset debug -L exercise -R wcet_budget --output-on-failure
```

**Follow-ups:**
1. Why is the answer usually smaller than `(1 − U) · T`?
2. The measured WCET of the new code is 60 % of the budget you found. Is that enough margin?

<details><summary>Hint 1</summary>

Build the combined task array once, with a placeholder for the new task at the right index; the
search changes only its `c`.
</details>
<details><summary>Hint 2</summary>

Search `[0, d]` with the invariant "lo passes". `mid = lo + (hi - lo + 1) / 2` rounds up, so the
loop always makes progress.
</details>
<details><summary>Answers to the follow-ups</summary>

1. Utilisation ignores timing. The new task must fit into the gaps that higher-priority tasks
   leave *before its deadline*, and every lower-priority task must still fit around it; with
   non-harmonic periods those gaps are smaller than the average idle time suggests.
2. Measured "worst cases" are optimistic: caches, branch history, inputs that weren't tested,
   interrupts during the measurement. Margins of 20 to 50 % over the measured value are common,
   plus run-time monitoring (deadline-miss counters, execution-time budgets in the RTOS) to catch
   what analysis missed.
</details>
