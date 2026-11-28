# 08 · Interview · A software timer service with callbacks

**Type:** implement · **Time:** 35-45 min

"Design a software timer module: many timers, one hardware tick." Every RTOS has one (FreeRTOS
software timers, Zephyr `k_timer`), and bare-metal firmware writes its own. It's a good
interview question because it combines callbacks with context, wrapping time arithmetic, and
re-entrancy: a callback that stops or restarts timers *while the service is iterating*.

```c
#define TIMER_MAX 8
typedef void (*timer_cb_t)(void *ctx);

typedef struct {
    bool active, periodic;
    uint32_t period_ms;
    uint32_t start_ms;      /* when the current period began */
    timer_cb_t cb;
    void *ctx;
} sw_timer_t;

typedef struct { sw_timer_t t[TIMER_MAX]; } timer_service_t;

void   timers_init(timer_service_t *s);
int    timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
                   timer_cb_t cb, void *ctx);          /* timer id, or -1 if full or invalid */
bool   timer_stop(timer_service_t *s, int id);         /* false if id invalid or not active */
size_t timers_process(timer_service_t *s, uint32_t now_ms);  /* runs due callbacks; returns how many */
```

## Rules
- A timer is due when `now_ms - start_ms >= period_ms`, computed in `uint32_t`, so it works
  across the 2^32 ms wrap. `period_ms` must be at least 1 and below 2^31, and `cb` must not
  be NULL.
- One-shot timers become inactive *before* their callback runs, so the callback may restart
  them (it gets the same or a different id).
- Periodic timers keep their phase: the next period starts at `start_ms + period_ms`, not at
  `now_ms`, so there is no drift. If processing was late by several periods, the timer fires
  **once**, and the missed periods are skipped (the start advances by whole periods until the
  timer is no longer due).
- Callbacks may call `timer_stop` (on any timer, including their own) and `timer_start`. A
  timer stopped by an earlier callback in the same `timers_process` call must not fire. A
  timer started during processing must not fire in that same call.
- `timers_process` fires timers in id order.

**Expected complexity:** O(TIMER_MAX) per call.

## Follow-ups
- This runs in a task. What changes if `timers_process` runs in the tick ISR?
- How would a sorted "delta list" make processing O(1) when nothing is due?
- Where does jitter come from, and how big can it get?

<details><summary>Hint 1</summary>

To stop timers started during processing from firing, take a snapshot first: build a local
`bool due[TIMER_MAX]` in a first pass, then fire in a second pass. Before each call, re-check
`active` (an earlier callback may have stopped that timer).
</details>
<details><summary>Hint 2</summary>

A slot freed and immediately reused by a callback could be mistaken for the old timer. Record
the `start_ms` and `cb` you saw in the snapshot pass, and fire only if they still match.
</details>
<details><summary>Hint 3</summary>

Catching up a periodic timer: `uint32_t missed = (now - start) / period;` and then
`start += missed * period;` (wrapping arithmetic is fine here). Update the timer before calling
the callback, so a callback that stops its own timer wins.
</details>
