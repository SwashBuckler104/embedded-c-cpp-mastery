# 01 · Warm-up · A two-stage queue pipeline

**Type:** implement (FreeRTOS) · **Time:** 15 min · needs `--preset freertos`

Build a pipeline: `sampler` → queue A → `filter` → queue B → (test). The filter task receives
raw samples, scales them (`out = raw * 2 + 1`), and forwards them. Both queues are created
statically, and the filter runs forever.

```c
#define PIPE_DEPTH 4
/* Create both queues and the filter task (priority 2). false on failure. */
bool pipeline_create(void);
QueueHandle_t pipeline_input(void);    /* queue A: int32_t items */
QueueHandle_t pipeline_output(void);   /* queue B: int32_t items */
```

## Constraints
- `xQueueCreateStatic` with `static` storage and `StaticQueue_t` buffers.
- The filter blocks indefinitely on receive (`portMAX_DELAY`) and on send.

<details><summary>Hint 1</summary>

Storage for a queue is `uint8_t storage[PIPE_DEPTH * sizeof(int32_t)]`.
</details>
<details><summary>Hint 2</summary>

`for (;;) { int32_t v; xQueueReceive(a, &v, portMAX_DELAY); v = v * 2 + 1; xQueueSend(b, &v, portMAX_DELAY); }`
</details>
<details><summary>Hint 3</summary>

Queues copy items by value. To pass large buffers, queue a pointer (into a pool) instead, and
think about ownership.
</details>
