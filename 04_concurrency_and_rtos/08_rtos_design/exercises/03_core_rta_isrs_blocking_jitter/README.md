# 03 · Core · Response-time analysis with ISRs, context switches, blocking and jitter

**Type:** implement · **Time:** 40 min

The textbook formula `R = C + Σ ⌈R/Tⱼ⌉ Cⱼ` assumes free context switches, no interrupts, no
shared resources and perfectly punctual releases. Real analysis adds all four:

```
w = (Cᵢ + 2·cs) + Bᵢ + Σ_isr ⌈w / T_isr⌉ · C_isr + Σ_{j higher} ⌈(w + Jⱼ) / Tⱼ⌉ · (Cⱼ + 2·cs)
Rᵢ = w + Jᵢ               schedulable if Rᵢ ≤ Dᵢ
```

- **ISRs** preempt every task: each is an extra highest-priority "task" with its handler time and
  minimum inter-arrival time
- **cs**: every job pays a switch in and a switch out
- **Bᵢ**: the longest time task *i* can be blocked by a lower-priority task holding a resource it
  needs (exercise 04 computes it)
- **Jⱼ**: release jitter, which lets a higher-priority task's releases bunch up

And when deadlines are shorter than periods, rate-monotonic isn't optimal; **deadline-monotonic**
(shorter deadline, higher priority) is.

```c
void dm_sort(rt_task_t *tasks, size_t n);
bool rta_analyse(const isr_t *isrs, size_t n_isr, const rt_task_t *tasks, size_t n,
                 uint32_t cs, uint32_t *resp);
```

Details are in [`api.h`](api.h); implement them in [`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R rta_isrs_blocking_jitter --output-on-failure
```

<details><summary>Hint 1</summary>

Start with `w = Cᵢ + 2·cs + Bᵢ`, compute the right-hand side, and repeat until it stops changing.
Stop as soon as `w + Jᵢ > Dᵢ`: the iteration never decreases.
</details>
<details><summary>Hint 2</summary>

Do the arithmetic in `uint64_t`: `⌈w/T⌉ · C` can overflow 32 bits for long windows and short
periods.
</details>
<details><summary>Hint 3</summary>

`dm_sort` must be stable. An insertion sort with a strict `>` comparison is.
</details>
