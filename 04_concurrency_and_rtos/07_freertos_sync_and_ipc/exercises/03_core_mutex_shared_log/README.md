# 03 · Core · Protect a shared log with a mutex

**Type:** implement (FreeRTOS) · **Time:** 20 min · needs `--preset freertos`

Three tasks at different priorities write multi-part log records into one shared buffer. A
record is written in pieces (`"[id]"`, a pause, then the body and a newline), so preemption in
the middle interleaves records. Make `log_record` atomic with respect to other tasks, using a
FreeRTOS **mutex** with a timeout.

```c
void log_init(void);                                   /* create the mutex statically */
/* Append "[<id>]<body>\n". false if the lock wasn't obtained within 50 ticks,
 * or the buffer is full. */
bool log_record(unsigned id, const char *body);
const char *log_text(void);
```

The test checks that every line in the final buffer is a well-formed record.

## Constraints
- `xSemaphoreCreateMutexStatic`, `xSemaphoreTake(m, pdMS_TO_TICKS(50))` and `xSemaphoreGive`. Give
  on **every** path once taken.
- Keep the provided `vTaskDelay(1)` *inside* the record. It's there to force preemption, and
  holding a mutex across a blocking call is allowed (a critical section isn't).

<details><summary>Hint 1</summary>

Why not `taskENTER_CRITICAL()`? It disables interrupts (or the scheduler), and you must not block
(`vTaskDelay`) inside it. Mutexes are for longer, possibly blocking sections.
</details>
<details><summary>Hint 2</summary>

Check the take result. On timeout, return false without touching the buffer.
</details>
<details><summary>Hint 3</summary>

A recursive mutex (`xSemaphoreCreateRecursiveMutexStatic`) would let `log_record` call itself
while holding the lock. A normal mutex would deadlock in that case.
</details>
