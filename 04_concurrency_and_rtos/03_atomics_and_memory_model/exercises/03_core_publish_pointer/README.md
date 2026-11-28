# 03 · Core · Publish a configuration by pointer (release/acquire)

**Type:** implement · **Time:** 20 min

A control loop reads its gains from a `config_t`. A supervisor thread occasionally builds a
**new** configuration in a spare buffer and publishes it by swapping one atomic pointer. Readers
never block and never see a half-written configuration. This is the core of read-copy-update
(RCU) and of the double/triple buffering used between a planner and a controller.

```c
typedef struct { float kp, ki, kd; uint32_t version; uint32_t checksum; } config_t;

void config_init(const config_t *initial);
/* Writer (one thread): copy *next into the spare buffer, then publish it. */
void config_publish(const config_t *next);
/* Reader (any thread): a pointer to the current, fully written configuration. */
const config_t *config_current(void);
```

## Constraints
- Two static buffers and an `_Atomic(const config_t *)`. No locks.
- Publish with `memory_order_release`, read with `memory_order_acquire`.
- One writer, and the writer may reuse a buffer only after the readers are done with it. The
  test models that with a hand-back counter. Real systems use RCU grace periods or a third buffer.

<details><summary>Hint 1</summary>

Writer: pick the buffer that is *not* current, fill it with plain stores, then
`atomic_store_explicit(&s_current, buf, memory_order_release)`.
</details>
<details><summary>Hint 2</summary>

Reader: `atomic_load_explicit(&s_current, memory_order_acquire)`. Every field write that came
before the release is now visible.
</details>
<details><summary>Hint 3</summary>

Why not `memory_order_relaxed` for the pointer? The reader could see the new pointer but stale
field values. On ARM that really happens. TSan reports it as a race on the fields.
</details>
