# 06 · Core · A time-triggered cooperative scheduler

**Type:** implement · **Time:** 30-40 min

Between a bare super-loop and an RTOS sits the cooperative scheduler: a table of tasks with
periods and offsets, run to completion from the main loop in table order (earlier rows have
priority). It's deterministic, has no context switches, and needs only one stack. Its weakness is
that a task that runs too long delays everyone, so the scheduler must *detect* overruns and must
not try to "catch up" by running a late task many times in a row.

```c
typedef void (*task_fn)(void *ctx);

void   sched_init(sched_t *s, uint32_t (*now_ms)(void));
bool   sched_add(sched_t *s, task_fn fn, void *ctx, uint32_t period_ms, uint32_t offset_ms);
size_t sched_run_once(sched_t *s);   /* one main-loop pass: run due tasks; returns how many ran */
```

## Rules
- A task is due when `now - next_due` is "non-negative" in wrap-safe arithmetic
  (`(int32_t)(now - next_due) >= 0`). The first due time is `now + offset` at `sched_add`.
- Due tasks run in table order, at most **once each** per pass. Read the time again before each
  task, because earlier tasks take time.
- After a task runs, `next_due += period`. If that's still not in the future (the task ran late by
  more than a period, or took longer than its period), count one **overrun** for it and skip the
  missed slots: advance `next_due` by whole periods until it's in the future. Never run a task twice
  in one pass to catch up.
- `sched_add` fails for a period of 0, a NULL function, or a full table (`SCHED_MAX`).

<details><summary>Hint 1</summary>

Per task, store `fn`, `ctx`, `period`, `next_due`, `runs` and `overruns`.
</details>
<details><summary>Hint 2</summary>

After running: `next_due += period;` then `if ((int32_t)(now_after - next_due) >= 0) { overruns++;
uint32_t behind = now_after - next_due; next_due += (behind / period + 1) * period; }`.
</details>
<details><summary>Hint 3</summary>

The test's tasks advance the fake clock to simulate execution time, so a long task really does make
the following tasks late.
</details>
