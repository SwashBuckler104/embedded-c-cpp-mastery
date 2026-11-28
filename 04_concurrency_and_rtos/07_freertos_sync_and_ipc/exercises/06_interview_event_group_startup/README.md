# 06 · Interview · Wait for subsystems with an event group

**Type:** implement (FreeRTOS) · **Time:** 20-30 min · needs `--preset freertos`

At boot, the flight-control task must not start until the IMU, the barometer **and** the GPS
have all initialised. It also must not wait forever: if any of them fails to come up within a
deadline, it reports which ones are missing and enters a degraded mode. An **event group** (a
set of bits that tasks set and wait on, with any/all semantics) does exactly this.

```c
#define READY_IMU  (1u << 0)
#define READY_BARO (1u << 1)
#define READY_GPS  (1u << 2)
#define READY_ALL  (READY_IMU | READY_BARO | READY_GPS)

void startup_init(void);                        /* create the event group statically */
void subsystem_ready(EventBits_t bit);          /* called by each driver task when it is up */
/* Block until all three are ready or `timeout` expires. Returns the bits that WERE set. */
EventBits_t wait_for_subsystems(TickType_t timeout);
```

## Constraints
- `xEventGroupCreateStatic`, `xEventGroupSetBits`, and
  `xEventGroupWaitBits(group, READY_ALL, pdFALSE, pdTRUE, timeout)`. Don't clear the bits on
  exit (other tasks may also wait), and wait for **all** bits.
- The return value tells the caller exactly which subsystems are missing after a timeout.

<details><summary>Hint 1</summary>

`xEventGroupWaitBits` returns the bit values at the moment it returned (on success or on
timeout).
</details>
<details><summary>Hint 2</summary>

`xClearOnExit = pdFALSE`, `xWaitForAllBits = pdTRUE`.
</details>
<details><summary>Hint 3</summary>

From an ISR use `xEventGroupSetBitsFromISR`, which defers the work to the timer daemon task. That
requires `configUSE_TIMERS` and `INCLUDE_xTimerPendFunctionCall`, both enabled in this course's
config.
</details>

## Follow-ups
- Event group vs three semaphores vs task notifications with bits: when does each fit?
- What's `xEventGroupSync` for? (A rendezvous: each task sets its bit and waits for everyone.)
