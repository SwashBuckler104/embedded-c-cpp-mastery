# 04 · Core · A time-triggered cooperative scheduler

**Type:** implement · **Time:** 30 min

Many small products have no RTOS: a timer interrupt increments a tick counter, and the main
loop runs each task whose period has elapsed. Tasks are short and never block, so they run to
completion, cooperatively. This is the classic super-loop scheduler, and it must keep working
when the tick counter wraps.

```c
#define SCHED_MAX_TASKS 8
typedef void (*task_fn)(void *ctx);
typedef struct {
    task_fn fn; void *ctx;
    uint32_t period;     /* ticks; 0 = one-shot */
    uint32_t next_run;   /* absolute tick of the next run */
    bool active;
} sched_task_t;
typedef struct { sched_task_t tasks[SCHED_MAX_TASKS]; uint32_t now; } scheduler_t;

void sched_init(scheduler_t *s, uint32_t start_tick);
/* First run at now + first_delay. false if the table is full. */
bool sched_add(scheduler_t *s, task_fn fn, void *ctx, uint32_t period, uint32_t first_delay);
void sched_tick(scheduler_t *s);           /* from the timer ISR: now++ */
void sched_run_pending(scheduler_t *s);    /* from the main loop */
```

## Rules
- A task is due when `now` has reached `next_run`. Compare wrap-safely:
  `(int32_t)(now - next_run) >= 0`, or the unsigned equivalent from exercise 01.
- Periodic tasks reschedule with `next_run += period` (fixed rate, no drift), not
  `next_run = now + period`. One-shots deactivate after running.
- No heap.

<details><summary>Hint 1</summary>

`sched_add` finds the first inactive slot and fills it with `next_run = now + first_delay`.
</details>
<details><summary>Hint 2</summary>

`sched_run_pending` loops over the slots: `if (active && due) { fn(ctx); reschedule or deactivate; }`.
</details>
<details><summary>Hint 3</summary>

With `next_run = now + period`, one late `run_pending` shifts every future run. With
`+= period`, the task catches up. Which do you want for a 100 Hz sensor read? For a 1 s
watchdog kick?
</details>

## Follow-ups
- What happens if a task takes longer than the tick? (The other tasks' latency grows. That's the
  cost of cooperation. An RTOS preempts instead.)
- How would you make `sched_tick` and `sched_run_pending` safe if `now` were 64 bits on a
  32-bit MCU?
