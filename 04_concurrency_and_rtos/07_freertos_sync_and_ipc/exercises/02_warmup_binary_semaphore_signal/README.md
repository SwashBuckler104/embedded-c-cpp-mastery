# 02 · Warm-up · Signal a task from an "ISR" with a binary semaphore

**Type:** implement (FreeRTOS) · **Time:** 10-15 min · needs `--preset freertos`

The classic deferred-interrupt pattern: the ISR *gives* a binary semaphore, and a handler task
blocked on *take* wakes and does the work. Implement both halves.

```c
void signal_init(void);              /* create the binary semaphore (statically) */
void button_isr(void);               /* "ISR": give from ISR, and yield if needed */
/* Handler: wait up to `timeout` ticks for a signal; true if one arrived. */
bool wait_for_button(TickType_t timeout);
```

## Constraints
- `button_isr` uses `xSemaphoreGiveFromISR` and `portYIELD_FROM_ISR`. Never use a blocking API in
  an ISR.
- Note the semantics: a binary semaphore **saturates**. Three ISRs before the handler runs leave
  *one* pending signal. The test checks this. Use a counting semaphore or a notification count
  (exercise 05) when every event matters.

<details><summary>Hint 1</summary>

`BaseType_t woken = pdFALSE; xSemaphoreGiveFromISR(s_sem, &woken); portYIELD_FROM_ISR(woken);`
</details>
<details><summary>Hint 2</summary>

`return xSemaphoreTake(s_sem, timeout) == pdTRUE;`
</details>
<details><summary>Hint 3</summary>

Host model: the test calls `button_isr` from its highest-priority task. On a Cortex-M, that body
would be the EXTI interrupt handler.
</details>
