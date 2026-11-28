# 03 · Core · Find the bug: publishing data with a volatile flag

**Type:** find the bug · **Time:** 15-20 min

A sensor thread fills a sample struct and sets a `volatile bool full` flag. The control thread
spins on the flag, copies the sample and clears the flag. It "works" on x86 at `-O0`. On a
dual-core ARM (or with a different optimiser), the consumer sometimes reads a half-written
sample, and TSan reports data races on both the sample and the flag.

```c
typedef struct { int32_t x, y, z; uint32_t seq; } sample_t;
void mailbox_publish(const sample_t *s);   /* producer: waits until the slot is empty, then fills it */
bool mailbox_take(sample_t *out);          /* consumer: true (and the sample) if one was waiting */
```

Fix [`exercise.c`](exercise.c) with C11 atomics. Run it with `--preset tsan`.

<details><summary>Hint 1</summary>

`volatile` stops the compiler caching `full`, but it doesn't order the writes to the sample
before the write to the flag, for the compiler or for the CPU.
</details>
<details><summary>Hint 2</summary>

Make the flag an `atomic_bool`. The producer stores `true` with `memory_order_release`, after
writing the data. The consumer loads it with `memory_order_acquire`, before reading the data.
</details>
<details><summary>Hint 3</summary>

The consumer's "slot is free again" store is also a release, and the producer's wait-for-empty
load is an acquire. That stops the producer overwriting a sample the consumer is still copying.
</details>

## Follow-ups
- Why does it seem to work on x86? (x86's strong ordering keeps stores in order in hardware, but
  the compiler may still reorder. ARM's weaker model can reorder in hardware too.)
- On a single-core Cortex-M with an ISR as the producer, is `volatile` plus a compiler barrier
  enough? (Practically yes, since one core sees its own stores in order. Atomics express the
  intent portably and cost nothing extra there.)
