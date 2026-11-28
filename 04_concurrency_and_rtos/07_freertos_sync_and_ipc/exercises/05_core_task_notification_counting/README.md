# 05 · Core · Count every event with task notifications

**Type:** implement (FreeRTOS) · **Time:** 20 min · needs `--preset freertos`

An encoder ISR fires in bursts, and the handler task must process **every** edge. A binary
semaphore would lose edges in a burst (exercise 02). Use the task's own **notification value**
as a counting semaphore. It's faster and smaller than a separate semaphore object, and it's the
FreeRTOS-recommended way to unblock one specific task.

```c
void encoder_init(TaskHandle_t handler);    /* remember which task to notify */
void encoder_isr(void);                     /* "ISR": count one edge */
/* Handler side: block up to `timeout` for edges; return how many arrived (0 on timeout),
 * taking ALL pending edges at once. */
uint32_t encoder_take_edges(TickType_t timeout);
```

## Constraints
- ISR: `vTaskNotifyGiveFromISR(handler, &woken); portYIELD_FROM_ISR(woken);`.
- Handler: `ulTaskNotifyTake(pdTRUE, timeout)`. `pdTRUE` clears the count to zero on exit and
  returns the count it had, so one wake-up processes a whole burst.
- Notifications target exactly one task. Name one case where a queue or semaphore is still the
  right tool.

<details><summary>Hint 1</summary>

`ulTaskNotifyTake(pdTRUE, ...)` returns the value *before* clearing it. That's the number of
edges since the last take.
</details>
<details><summary>Hint 2</summary>

With `pdFALSE` it decrements by one per call instead, which is like a counting semaphore taken
one at a time.
</details>
<details><summary>Hint 3</summary>

Notifications can't have multiple waiting tasks, and the ISR can't know whether the task is
listening. A queue is needed when there's data to carry or several consumers.
</details>
