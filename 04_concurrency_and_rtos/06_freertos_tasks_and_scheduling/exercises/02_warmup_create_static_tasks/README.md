# 02 · Warm-up · Create tasks with static memory

**Type:** implement (FreeRTOS) · **Time:** 15 min · needs `--preset freertos`

Create three worker tasks **without any heap allocation**: their stacks and control blocks are
static arrays, passed to `xTaskCreateStatic`. Each worker adds its `id` to a shared total
`ITERATIONS` times, then deletes itself.

```c
#define NUM_WORKERS 3
#define ITERATIONS  100
/* Create the workers (priorities 1, 2, 3 for ids 1, 2, 3). Return the number created. */
int create_workers(void);
/* Read by the test after the scheduler stops. */
extern volatile uint32_t g_total;
extern volatile uint32_t g_finished;
```

Each worker loop: `g_total += id; taskYIELD();`, repeated `ITERATIONS` times, then
`g_finished++` inside a critical section, then `vTaskDelete(NULL)`.

## Constraints
- `configSUPPORT_STATIC_ALLOCATION` is on. Use `xTaskCreateStatic` with
  `static StaticTask_t` and `static StackType_t[configMINIMAL_STACK_SIZE]` per task.
- Pass each worker its id through `pvParameters`.
- Protect the shared updates with `taskENTER_CRITICAL()`/`taskEXIT_CRITICAL()`. The workers have
  different priorities, so preemption can interleave them.

<details><summary>Hint 1</summary>

`xTaskCreateStatic(worker, "w1", configMINIMAL_STACK_SIZE, (void *)(uintptr_t)1, 1, s_stack[0], &s_tcb[0])`
returns the task handle, or NULL if a pointer argument was NULL.
</details>
<details><summary>Hint 2</summary>

In the worker, recover the id with `(uint32_t)(uintptr_t)pvParameters`.
</details>
<details><summary>Hint 3</summary>

A FreeRTOS task function must never return. End with `vTaskDelete(NULL)`.
</details>
