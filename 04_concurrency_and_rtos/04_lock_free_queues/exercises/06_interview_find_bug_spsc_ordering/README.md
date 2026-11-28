# 06 · Interview · Find the bug: the SPSC queue that works on x86

**Type:** find the bug · **Time:** 15-20 min

A colleague's SPSC queue passes every test on their x86 laptop. On the dual-core target, the
consumer occasionally reads a slot *before* the producer's data lands, and TSan reports a data
race on the buffer. The code in [`exercise.c`](exercise.c) uses atomics, so what's wrong?

```c
bool q_push(queue_t *q, uint64_t v);
bool q_pop(queue_t *q, uint64_t *out);
```

Fix it with the minimum change. Run it with `--preset tsan`.

<details><summary>Hint 1</summary>

Look at the memory order on each index *store* and on each load of the *other* side's index.
</details>
<details><summary>Hint 2</summary>

`relaxed` makes the index update atomic, but lets the CPU and compiler make it visible before
the slot write it was supposed to publish.
</details>
<details><summary>Hint 3</summary>

Publishing stores need `release`, and the loads that observe them need `acquire`. Each side's
load of its *own* index can stay relaxed.
</details>

## Follow-ups
- Why does it work on x86 anyway? (x86-TSO doesn't reorder stores with stores, or loads with
  loads, in hardware. Only the compiler could break it, and at `-O0` it doesn't.)
- What does the fixed version cost on x86? On ARMv8? (x86: nothing extra. ARMv8: `STLR`/`LDAR`
  instead of `STR`/`LDR`.)
