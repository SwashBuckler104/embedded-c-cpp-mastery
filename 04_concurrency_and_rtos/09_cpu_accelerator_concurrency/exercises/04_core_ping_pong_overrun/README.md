# 04 · Core · Ping-pong buffers with a DMA that never waits

**Type:** implement · **Time:** 30 min

An ADC streams samples through a circular DMA into two halves of a buffer. The half-transfer and
transfer-complete interrupts say "one more block is ready", and the main loop processes it while
the engine fills the other half. The engine **doesn't wait**: if the main loop is late, the block it
is about to read, or is reading, gets overwritten. Silent corruption is the worst outcome; a
counted, recoverable drop is acceptable.

```
 block:   0      1      2      3      4
 half:    A      B      A      B      A
              ▲ block 0 is intact until block 1 completes
                (then the engine starts writing block 2 over it)
```

```c
void pp_dma_block_done_isr(pingpong_t *p);                 /* filled++ */
pp_status_t pp_process(pingpong_t *p, pp_fn fn, void *ctx);  /* PP_NONE, PP_OK or PP_OVERRUN */
```

The exact rules are in [`api.h`](api.h). Implement [`exercise.c`](exercise.c). The test plays the
DMA engine, including completing blocks while your `fn` is running.

```sh
ctest --preset debug -L exercise -R ping_pong_overrun --output-on-failure
```

**Follow-up:** the check after `fn` can't catch an overwrite that starts after the check but before
`fn`'s output is used. Why doesn't that matter?

<details><summary>Hint 1</summary>

With `n = consumed` and `f = filled`: nothing to do if `f <= n`; block `n` already lost if
`f > n + 1`; otherwise process it.
</details>
<details><summary>Hint 2</summary>

After `fn` returns, read `filled` again. If it's now `> n + 1`, the engine started block `n + 2`
(same half as `n`) while `fn` was reading.
</details>
<details><summary>Answer to the follow-up</summary>

`fn` has finished reading the samples by then; what it produced is in its own memory. Only reads
of the half during `fn` can be torn, and the second check covers exactly that window.
</details>
