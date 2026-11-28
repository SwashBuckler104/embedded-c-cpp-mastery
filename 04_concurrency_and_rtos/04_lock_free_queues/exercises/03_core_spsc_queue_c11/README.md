# 03 · Core · A lock-free SPSC queue: ISR to task

**Type:** implement · **Time:** 25-35 min

Turn exercise 01's ring buffer into a **wait-free single-producer single-consumer** queue that
an ISR (producer) and a task (consumer) can use concurrently, without disabling interrupts.

```c
#define SPSC_CAP 64u   /* power of two */
typedef struct {
    uint32_t buf[SPSC_CAP];
    _Alignas(64) atomic_uint head;   /* written only by the producer */
    _Alignas(64) atomic_uint tail;   /* written only by the consumer */
} spsc_t;

void spsc_init(spsc_t *q);
bool spsc_push(spsc_t *q, uint32_t v);      /* producer only; false if full */
bool spsc_pop(spsc_t *q, uint32_t *out);    /* consumer only; false if empty */
```

## Constraints
- Each side writes **only its own index**. There are no read-modify-writes on shared variables,
  so plain atomic loads and stores are enough.
- Producer: read its own `head` relaxed, read `tail` with **acquire** (the slot really is free),
  write the slot, publish `head + 1` with **release**.
- Consumer: mirror image. Read `head` with **acquire** (the slot really is written), read the
  slot, publish `tail + 1` with **release**.
- TSan-clean, in order, with no loss across 500,000 items (the test checks all three).

<details><summary>Hint 1</summary>

Start from the single-threaded ring buffer. Change the index fields to `atomic_uint`, and decide
the order of each load and store.
</details>
<details><summary>Hint 2</summary>

The release on `head` is what makes the slot's contents visible before the consumer is allowed
to read it.
</details>
<details><summary>Hint 3</summary>

Why `_Alignas(64)` on the indices? Without it, both indices share a cache line, and every push
invalidates the consumer's cached copy (false sharing). It's harmless on a single-core MCU.
</details>

## Follow-ups
- Why does SPSC need no CAS, while MPSC does? (Two producers would both read the same `head` and
  claim the same slot.)
- On a single-core Cortex-M, what do the acquire and release compile to? (Plain `LDR`/`STR` plus
  compiler ordering. On multicore, a `DMB`.)
- What should a UART ISR do when `push` fails? (Count an overrun, drop the byte, never block.)
