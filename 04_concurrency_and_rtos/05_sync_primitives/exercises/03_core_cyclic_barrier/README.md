# 03 · Core · A reusable (cyclic) barrier

**Type:** implement · **Time:** 30 min

Parallel per-frame work (four threads each filtering a quarter of an image, then a fusion step)
needs a **barrier**: nobody starts frame *n*+1 until everyone has finished frame *n*. Unlike a
latch, a barrier is reused every frame, and that's where naive versions break.

```c
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t all_arrived;
    uint32_t parties, waiting, generation;
} cbarrier_t;

int cbarrier_init(cbarrier_t *b, uint32_t parties);
bool cbarrier_wait(cbarrier_t *b);   /* true in exactly one thread per phase: the last to arrive */
```

The return value works like `PTHREAD_BARRIER_SERIAL_THREAD`: one thread per phase is told it
may do the per-phase step (combine results, swap buffers). Implement `cbarrier_wait` in
[`exercise.c`](exercise.c).

```sh
ctest --preset tsan -L exercise -R cyclic_barrier --output-on-failure
```

**Follow-up:** why does `while (waiting != parties) wait(...)` fail on the second phase?

<details><summary>Hint 1</summary>

The last thread to arrive resets `waiting` to 0, advances `generation`, and broadcasts.
</details>
<details><summary>Hint 2</summary>

The others remember the generation they arrived in and wait in a loop until it changes.
</details>
<details><summary>Answer to the follow-up</summary>

The last arrival must reset `waiting` for the next phase, so by the time a sleeping thread wakes
the condition `waiting == parties` is false again, and it goes back to sleep forever. Worse, a
fast thread may already have arrived for the next phase and incremented the count. The
generation number answers the right question: "has *my* phase completed?"
</details>
