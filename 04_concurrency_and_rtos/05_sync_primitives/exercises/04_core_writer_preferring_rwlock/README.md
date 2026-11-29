# 04 · Core · Writers first: a read-write lock that doesn't starve writers

**Type:** implement · **Time:** 30 min

[`exercise.c`](exercise.c) has a working read-write lock with one problem: it prefers readers. If
the 1 kHz control loops on four threads keep taking read locks, there's almost never a moment with
zero readers, and the parameter service's write lock waits for seconds. Change the policy to
**writer preference**:

- a writer that is waiting blocks new readers (readers already inside finish normally)
- the last reader out wakes one waiting writer
- when a writer leaves, another waiting writer goes first; if none, all waiting readers go together
- `rw_waiting_writers` reports how many writers are queued

```c
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t readers_ok, writer_ok;
    uint32_t active_readers, waiting_writers;
    bool writer_active;
} rwlock_t;
```

The full API is in [`api.h`](api.h).

```sh
ctest --preset tsan -L exercise -R writer_preferring_rwlock --output-on-failure
```

**Follow-up:** writer preference can starve readers instead. What policy avoids starving either
side?

<details><summary>Hint 1</summary>

`rw_wrlock` increments `waiting_writers` before it starts waiting and decrements it once it has
the lock. Readers wait while `writer_active || waiting_writers > 0`.
</details>
<details><summary>Hint 2</summary>

`rw_wrunlock`: signal `writer_ok` if writers are waiting, otherwise broadcast `readers_ok`.
</details>
<details><summary>Answer to the follow-up</summary>

Alternate phases: when a writer leaves, admit all readers that were waiting at that moment
(a batch), then the next writer, and so on. Serving all requests in FIFO order, with
consecutive readers admitted together, also bounds every wait.
</details>
