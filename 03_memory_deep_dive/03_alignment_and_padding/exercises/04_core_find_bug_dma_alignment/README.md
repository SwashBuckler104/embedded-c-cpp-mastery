# 04 · Core · Find the bug: the DMA engine that rejects our buffers

**Type:** find the bug · **Time:** 15 min

The SPI driver's DMA engine (and the data cache on a Cortex-M7) requires transfer buffers to
start on a **32-byte boundary**, and their size to be a multiple of 32, so cache clean and
invalidate operations never touch neighbouring data. The driver context in
[`exercise/spi_ctx.h`](exercise/spi_ctx.h) keeps the buffers inline. `dma_start()` rejects
them, and transfers never run.

Fix the struct definition in `exercise/spi_ctx.h` (the driver code and API stay as they are):

```c
#define DMA_ALIGN 32u
typedef struct { uint8_t state; uint8_t rx[64]; uint8_t tx[64]; } spi_ctx_t;  /* as given */
/* Starts both DMA transfers; false if the engine rejected a buffer. */
bool spi_transfer(spi_ctx_t *ctx, size_t len);
```

<details><summary>Hint 1</summary>

Print `offsetof(spi_ctx_t, rx)`. What alignment does the struct as a whole get?
</details>
<details><summary>Hint 2</summary>

C11 `_Alignas(32)` on a member raises that member's alignment, and with it the struct's.
</details>
<details><summary>Hint 3</summary>

With `_Alignas(32)` on `rx` and `tx` (both 64 bytes), `state` shares no cache line with either
buffer. Instances must also be allocated with that alignment: static objects get it
automatically, and heap objects need `aligned_alloc`.
</details>

## Follow-ups
- Why can a cache *invalidate* on a buffer that shares a line with `state` corrupt `state`?
  (The invalidate throws away a dirty CPU write to `state` in that line.)
- How do vendor HALs express this (`__ALIGNED(32)`, `ALIGN_32BYTES`, linker sections in
  non-cacheable RAM)?
