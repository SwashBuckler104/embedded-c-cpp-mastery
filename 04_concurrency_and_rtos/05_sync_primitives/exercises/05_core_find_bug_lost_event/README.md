# 05 · Core · Find the bug: the completion event that gets lost

**Type:** find the bug · **Time:** 20 min

A driver task starts a DMA transfer and waits for its completion event with a timeout. The
completion interrupt (here, another thread) sets the event:

```c
dma_start(buf, len);
if (!event_wait_for(&dma_done, 10)) {
    report_timeout();     /* fires about once an hour, though the DMA always completes */
}
```

On the bench it works. In the field the timeout fires now and then, always on short transfers,
and once in a while `event_wait_for` returns true when nothing was set. There are two related bugs
in [`exercise.c`](exercise.c). The intended behaviour is documented in [`api.h`](api.h).

```sh
ctest --preset tsan -L exercise -R lost_event --output-on-failure
```

<details><summary>Hint 1</summary>

What happens to `pthread_cond_signal` when no thread is waiting on the condition variable yet?
Which transfers finish before the task reaches its wait?
</details>
<details><summary>Hint 2</summary>

POSIX allows `pthread_cond_timedwait` to return 0 without any signal. What should the waiter check
when it wakes?
</details>
<details><summary>Hint 3</summary>

A condition variable must always come with a predicate: shared state, changed under the mutex,
re-checked in a loop. Here the predicate is `signalled`.
</details>
