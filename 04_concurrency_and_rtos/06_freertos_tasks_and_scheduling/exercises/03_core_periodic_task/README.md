# 03 · Core · A drift-free periodic task with deadline-miss detection

**Type:** implement (FreeRTOS) · **Time:** 20-30 min · needs `--preset freertos`

A 200 Hz sensor task must sample on a fixed grid of ticks, whatever its processing time, and
must **detect and count** cycles where the work overran the period. A late cycle must not shift
the whole grid.

```c
typedef struct {
    TickType_t period;            /* ticks */
    uint32_t cycles;              /* run this many cycles, then signal done and suspend */
    TickType_t (*work)(uint32_t cycle); /* does the work, returns the ticks it took (simulated) */
    TickType_t wake[32];          /* out: tick at the start of each cycle */
    uint32_t misses;              /* out: cycles whose deadline had already passed */
    volatile bool done;
} periodic_cfg_t;

void periodic_task(void *pv);     /* pv points to a periodic_cfg_t */
```

## Rules
- Use `xTaskDelayUntil(&last_wake, period)`. In FreeRTOS V11 it returns `pdFALSE` when it
  didn't need to block, because the next wake time had already passed. Count those as misses.
- Record `xTaskGetTickCount()` at the start of every cycle into `wake[cycle]`.
- After `cycles` cycles, set `done = true` and suspend the task (a task must never return).

<details><summary>Hint 1</summary>

Initialise `last_wake = xTaskGetTickCount()` once, before the loop, never inside it.
</details>
<details><summary>Hint 2</summary>

`if (xTaskDelayUntil(&last, cfg->period) == pdFALSE) cfg->misses++;`
</details>
<details><summary>Hint 3</summary>

After an overrun, `xTaskDelayUntil` returns immediately and `last` still advances by exactly one
period. The grid is preserved, and the task catches up.
</details>

## Follow-ups
- What should a control loop do after a miss: run the late cycle, skip it, or enter a safe
  state? Who decides?
- How would you measure actual execution time on target? (DWT cycle counter, or a GPIO toggle
  watched on a logic analyser.)
