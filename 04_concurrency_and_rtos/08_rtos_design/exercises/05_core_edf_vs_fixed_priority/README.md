# 05 · Core · Simulate it: EDF versus fixed priority

**Type:** implement · **Time:** 40 min

Fixed-priority scheduling (what FreeRTOS, Zephyr and most RTOSes do) can guarantee deadlines only
up to the Liu & Layland bound in general, though often more for a specific set. **Earliest
deadline first (EDF)**, which always runs the job whose absolute deadline is soonest, meets every
implicit deadline as long as `U ≤ 1`. Write a tick-level simulator for both and see the
difference:

```
 A: C=2 T=4,  B: C=3 T=6   (U = 1.0)

 fixed priority (A > B):   A A B B A A B ... B's first job needs 3 ticks by t=6: it gets 2. Miss.
 EDF:                      A A B B B A A B A A B B   every deadline met
```

```c
sim_result_t simulate(const task_t *tasks, size_t n, policy_t policy, uint32_t horizon, char *timeline);
```

The rules (release at multiples of T, drop a job that misses, EDF tie-break, what counts as a
preemption) are in [`api.h`](api.h). Implement it in [`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R edf_vs_fixed_priority --output-on-failure
```

**Follow-ups:**
1. If EDF is better, why do almost all RTOSes use fixed priorities?
2. What happens to each policy under overload (U > 1)?

<details><summary>Hint 1</summary>

Keep, per task, the remaining work of its current job and the job's release time. Each tick:
release jobs whose period starts (counting a miss if the previous job isn't done), pick a job, run
it for one tick, record its response time if it finished.
</details>
<details><summary>Hint 2</summary>

A preemption: the job that ran in the previous tick still has work left, but a different job runs
in this tick.
</details>
<details><summary>Answers to the follow-ups</summary>

1. Fixed priorities are simple to implement (a ready list per priority, O(1) selection), easy to
   reason about per task, cheap at run time, and supported by the analysis tools and safety
   standards. EDF needs deadline bookkeeping on every release, and its behaviour on overload is
   worse.
2. Under fixed priorities, overload hits the lowest-priority tasks first, predictably; the
   important high-priority work keeps its deadlines. Under EDF, overload can cascade: every task
   starts missing (the "domino effect"), which is why EDF systems need admission control.
</details>
