# 04 · Core · A watchdog supervisor for several tasks

**Type:** implement · **Time:** 25-30 min

A hardware watchdog resets the MCU unless it's "kicked" regularly. Kicking it from wherever
happens to run often proves almost nothing. A **supervisor** kicks only when *every* monitored
activity (control loop, sensor reader, comms handler) has checked in recently, so a hung or starved
task causes a reset, and the supervisor can record *which* task it was before the reset.

```c
#define WDG_MAX_TASKS 8
int  wdg_register(wdg_sup_t *s, uint32_t max_period_ms, uint32_t now_ms);  /* task id, or -1 if full or period 0 */
void wdg_checkin(wdg_sup_t *s, int id, uint32_t now_ms);                  /* "I made progress" */
bool wdg_service(wdg_sup_t *s, uint32_t now_ms);                          /* main loop: kick if all are healthy */
```

`wdg_service` calls `hw_watchdog_kick()` (provided by the test) and returns true only if every
registered task has checked in within its `max_period_ms`. Otherwise it records the first
overdue task's id in `s->culprit`, returns false, and **latches**: it never kicks again, so the
hardware watchdog expires and resets the system. Use wrap-safe time arithmetic.

<details><summary>Hint 1</summary>

Store `last_checkin` per task, starting at the registration time. Healthy means
`now - last_checkin <= max_period`.
</details>
<details><summary>Hint 2</summary>

Keep a `failed` flag in the supervisor. Once set, `wdg_service` returns false immediately.
</details>
<details><summary>Hint 3</summary>

In a real system `culprit` goes into a RAM section that survives the watchdog reset (or the
supervisor's own early-warning interrupt writes it to flash), so the next boot can report it.
</details>
