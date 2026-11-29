# 01 · Warm-up · A one-job mailbox between the CPU and an accelerator

**Type:** implement · **Time:** 15 min

The simplest CPU-accelerator interface: one job slot and one status word. The CPU writes the
arguments, then the status; the device reads the status, then the arguments; the result comes back
the same way. Getting the order of those accesses right is the whole exercise.

```
 EMPTY ──cpu_submit──► SUBMITTED ──dev_take──► RUNNING ──dev_complete──► DONE ──cpu_collect──► EMPTY
```

```c
typedef struct { uint32_t arg[4]; uint32_t result; atomic_uint state; } mailbox_t;
bool cpu_submit(mailbox_t *m, const uint32_t arg[4]);
bool cpu_collect(mailbox_t *m, uint32_t *result);
bool dev_take(mailbox_t *m, uint32_t arg[4]);
void dev_complete(mailbox_t *m, uint32_t result);
```

Implement them in [`exercise.c`](exercise.c) with explicit memory orders. The test runs the device
as a thread; ThreadSanitizer checks that `arg` and `result` (plain fields) are properly ordered by
the state transitions.

```sh
ctest --preset tsan -L exercise -R job_mailbox --output-on-failure
```

**Follow-up:** on real hardware the device isn't a thread, and the mailbox lives in memory shared
over a bus. What replaces the release store in `cpu_submit`, and what replaces the acquire load in
`cpu_collect`?

<details><summary>Hint 1</summary>

Data first, then the state with `memory_order_release`. Read the state with
`memory_order_acquire` before touching the data.
</details>
<details><summary>Hint 2</summary>

Each transition is made by exactly one side, so no compare-and-swap is needed.
</details>
<details><summary>Answer to the follow-up</summary>

Before the status write: a DMB (or DSB if the status write is to a device register that must
complete), plus a cache clean of the argument lines if the shared memory is cacheable and the
device isn't coherent. After reading a DONE status: a DMB before reading the result, plus a cache
invalidate of the result lines on a non-coherent system. See
[03/08 Caches](../../../../03_memory_deep_dive/08_caches/lesson.md) and
[03/09 Barriers](../../../../03_memory_deep_dive/09_memory_barriers/lesson.md).
</details>
