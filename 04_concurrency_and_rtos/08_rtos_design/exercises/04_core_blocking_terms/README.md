# 04 · Core · Blocking terms: priority ceiling versus priority inheritance

**Type:** implement · **Time:** 35 min

The `Bᵢ` in response-time analysis is how long task *i* can wait for a **lower**-priority task
to leave a critical section. Without a protocol it's unbounded (priority inversion: medium-priority
tasks preempt the holder indefinitely). The two standard protocols bound it differently:

- **Priority inheritance (PIP):** the holder runs at the priority of the highest task waiting for
  it. Task *i* can still be blocked once per lower-priority task and once per resource, so
  blocking can **chain**.
- **Priority ceiling (PCP, and its immediate variant, also called the highest locker protocol):**
  each resource has a **ceiling**, the highest priority of any task that uses it. Task *i* is
  blocked by **at most one** lower-priority critical section, on a resource whose ceiling is at
  or above *i*'s priority. PCP also prevents deadlock.

```
 resource ceiling: highest priority among its users          task 0 = highest priority

   R0 SPI   used by 0, 2, 3   ceiling 0     a section of task j on resource r can block task i
   R1 log   used by 1, 3      ceiling 1     iff  j is lower than i  and  ceiling(r) is i or higher
   R2 cfg   used by 2, 3      ceiling 2
```

```c
void resource_ceilings(const crit_section_t *cs, size_t n_cs, size_t n_resources, uint8_t *ceiling);
void pcp_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources, uint32_t *blocking);
void pip_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources, uint32_t *blocking);
```

The exact rules are in [`api.h`](api.h); implement them in [`exercise.c`](exercise.c). Up to 32
tasks and 32 resources.

```sh
ctest --preset debug -L exercise -R blocking_terms --output-on-failure
```

**Follow-up:** FreeRTOS mutexes implement priority inheritance, not ceilings. How would you get
ceiling-like behaviour on it?

<details><summary>Hint 1</summary>

Ceilings first: for each section, `ceiling[r] = min(ceiling[r], task)`.
</details>
<details><summary>Hint 2</summary>

Why does the condition use the resource's ceiling and not "task *i* uses it"? A low task holding
R0 inherits (or, under PCP, runs at) priority 0, so it delays every task between, including ones
that never touch R0.
</details>
<details><summary>Answer to the follow-up</summary>

Raise the task's priority to the resource's ceiling with `vTaskPrioritySet` around the critical
section (the immediate ceiling protocol), or protect very short sections by masking interrupts up
to a ceiling with `taskENTER_CRITICAL`/`BASEPRI`, which is the immediate ceiling protocol applied
to interrupts.
</details>
