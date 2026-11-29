# 06 · Core · A timeline fence that survives wraparound

**Type:** implement · **Time:** 25 min

Instead of a done-flag per job, number the jobs and let the device publish the number of the last
one it finished. "Is job 41 done?" becomes one atomic load and a comparison, and any number of
waiters can ask about any job. GPU and accelerator APIs call this a timeline semaphore, a fence
value or a sync point.

The catch is the comparison. A 32-bit counter at 1000 jobs per second wraps in about 50 days,
well within a robot's uptime, and `completed >= fence` is wrong at the wrap.

```
 fences:   ... 0xFFFFFFFE  0xFFFFFFFF  0x00000000  0x00000001 ...
 completed = 0x00000000:  is 0xFFFFFFFF done?   0 >= 0xFFFFFFFF  -> "no"   (wrong)
                          distance 0 - 0xFFFFFFFF = 1 (mod 2^32), "positive" -> "yes"
```

```c
uint32_t tl_next(timeline_t *t);
void tl_signal(timeline_t *t, uint32_t fence);
bool tl_signaled(timeline_t *t, uint32_t fence);
uint32_t tl_pending(timeline_t *t);
bool tl_wait(timeline_t *t, uint32_t fence, uint32_t max_yields);
```

Implement them in [`exercise.c`](exercise.c). The threaded test starts just before the wrap.

```sh
ctest --preset tsan -L exercise -R timeline_fence --output-on-failure
```

<details><summary>Hint 1</summary>

`fence` is done when `completed - fence` (unsigned, modulo 2^32) is "small", that is, its top bit
is clear. That's correct as long as fewer than 2^31 jobs are ever outstanding.
</details>
<details><summary>Hint 2</summary>

`tl_signal` publishes the job's results: release. `tl_signaled` precedes reading them: acquire.
</details>
<details><summary>Why not just use 64 bits?</summary>

Often you should: a 64-bit counter never wraps in practice. But on a 32-bit MCU a 64-bit atomic
usually isn't lock-free (Cortex-M has no 64-bit exclusive load/store, so the compiler falls back
to a library call that takes a lock or masks interrupts), and hardware completion registers are
frequently 32 bits or fewer. The same
modular comparison is used for TCP sequence numbers and RTOS tick counts.
</details>
