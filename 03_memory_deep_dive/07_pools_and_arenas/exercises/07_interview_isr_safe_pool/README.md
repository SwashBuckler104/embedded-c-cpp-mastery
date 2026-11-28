# 07 · Interview · A pool shared by an ISR and a task

**Type:** implement · **Time:** 25-30 min

"A UART receive ISR allocates message buffers from a pool, and a processing task frees them.
Make the pool safe." On a single-core MCU the answer is a **short critical section** around
the free-list update. On Cortex-M that means saving PRIMASK and disabling interrupts, then
restoring the *saved* value, which makes the critical section safe to nest.

The platform's critical-section primitives are injected so the pool is testable on the host:

```c
typedef struct {
    uint32_t (*enter)(void);         /* disable interrupts, return the previous state */
    void (*exit)(uint32_t previous); /* restore exactly that state */
} crit_ops_t;

bool  ipool_init(ipool_t *p, void *mem, size_t mem_size, size_t block_size, const crit_ops_t *ops);
void *ipool_alloc(ipool_t *p);           /* callable from ISR and task context */
void  ipool_free(ipool_t *p, void *blk); /* callable from ISR and task context */
size_t ipool_free_count(const ipool_t *p);
```

## Rules
- Every read-modify-write of the free list and the counter happens between one `enter()` and
  its matching `exit(saved)`.
- Keep the critical section minimal: no loops, no `memset`, no calls other than the list update.
- Pass `exit` the value `enter` returned. Don't call a hard "enable interrupts", or a call made
  with interrupts already disabled would re-enable them.

The test checks the pairing and nesting with a fake, and then hammers the pool from two real
threads. The thread test's `enter`/`exit` are a mutex, standing in for "interrupts disabled".
Run it under `--preset tsan` too.

<details><summary>Hint 1</summary>

Start from exercise 03's pool, and wrap the body of alloc and free.
</details>
<details><summary>Hint 2</summary>

`const uint32_t s = p->ops->enter(); ...; p->ops->exit(s);`, with exactly one exit on every path,
including the "pool empty" early return.
</details>
<details><summary>Hint 3</summary>

On Cortex-M the real ops are `__get_PRIMASK(); __disable_irq();` and `__set_PRIMASK(s)`. With
FreeRTOS, use `taskENTER_CRITICAL_FROM_ISR()`/`taskEXIT_CRITICAL_FROM_ISR(s)` in ISRs.
</details>

## Follow-ups
- Why not a mutex? (An ISR can't block on one.)
- Could a lock-free pool (a CAS on the head) replace the critical section? What's the ABA problem
  there? (See `04_concurrency_and_rtos/03_atomics_and_memory_model`.)
- What's the worst-case interrupt latency this adds?
