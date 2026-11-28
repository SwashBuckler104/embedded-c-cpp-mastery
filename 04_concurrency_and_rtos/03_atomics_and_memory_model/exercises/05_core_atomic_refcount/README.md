# 05 · Core · Reference counting with the right memory orders

**Type:** implement · **Time:** 20 min

A camera frame buffer is shared by several consumers (detector, logger, streamer). Each
consumer *retains* it while using it and *releases* it when done. The last release returns the
buffer to its pool. This is what `std::shared_ptr` and many zero-copy frameworks (ROS 2 loaned
messages, GStreamer buffers) do inside.

```c
typedef struct shared_buf {
    atomic_uint refs;
    void (*destroy)(struct shared_buf *self);   /* called exactly once, by the last release */
    uint8_t data[64];
} shared_buf_t;

void sb_init(shared_buf_t *b, void (*destroy)(shared_buf_t *));  /* refs = 1 */
void sb_retain(shared_buf_t *b);
void sb_release(shared_buf_t *b);
```

## Constraints
- `retain`: an increment with **relaxed** ordering. Taking a reference needs no ordering,
  because you already hold one.
- `release`: a decrement whose **release** half publishes this owner's writes, and whose
  **acquire** half lets the last owner see everyone else's writes before calling `destroy`. Use
  `acq_rel` on the decrement. The textbook alternative (a release decrement, then
  `atomic_thread_fence(memory_order_acquire)` in the last owner) is equivalent, but
  ThreadSanitizer doesn't model standalone fences and reports a false race, so use `acq_rel`
  here. The test checks this under TSan.
- `destroy` runs exactly once.

<details><summary>Hint 1</summary>

`if (atomic_fetch_sub_explicit(&b->refs, 1, memory_order_acq_rel) == 1) { b->destroy(b); }`
</details>
<details><summary>Hint 2</summary>

`fetch_sub` returns the value *before* subtracting, so `1` means "I was the last owner".
</details>
<details><summary>Hint 3</summary>

Why not relaxed everywhere? The thread that destroys the buffer could reset or reuse it while
another thread's last write to `data` isn't yet visible to it. TSan reports that as a race
between the writer and `destroy`.
</details>
