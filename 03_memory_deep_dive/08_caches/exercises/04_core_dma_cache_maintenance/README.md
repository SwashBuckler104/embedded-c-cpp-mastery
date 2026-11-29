# 04 · Core · Cache maintenance around DMA

**Type:** implement · **Time:** 30-40 min

On a core with a write-back data cache (Cortex-M7, Cortex-A), the CPU and a DMA engine can see
different data at the same address: the CPU reads and writes through the cache, while DMA reads
and writes RAM directly. Unless software keeps them in step, DMA transmits stale data and the CPU
reads stale receive buffers. The test simulates exactly that: a write-back, write-allocate cache
with 32-byte lines in front of RAM, a DMA engine that bypasses it, and the maintenance operations
a real core offers (CMSIS: `SCB_CleanDCache_by_Addr`, `SCB_InvalidateDCache_by_Addr`):

```c
void dcache_clean(uint32_t addr, size_t len);      /* write dirty lines back to RAM; keep them */
void dcache_invalidate(uint32_t addr, size_t len); /* drop lines WITHOUT writing them back */
void dma_hw_tx(uint32_t addr, size_t len);         /* DMA reads RAM and sends it */
void dma_hw_rx(uint32_t addr, size_t len);         /* DMA starts writing RAM */
```

Each maintenance call acts on every line that overlaps `[addr, addr + len)`. Implement:

```c
#define DCACHE_LINE 32u

/* A buffer DMA may use: non-empty, starting on a line boundary, a whole number of lines long. */
bool dma_buf_ok(uint32_t addr, size_t len);

/* Transmit: make RAM hold what the CPU wrote, then start the DMA. -1 for a bad buffer, with no
 * maintenance and no DMA. */
int dma_send(uint32_t addr, size_t len);

/* Receive: make sure no line of the buffer can later be written back over the DMA's data, then
 * start the DMA. -1 for a bad buffer. */
int dma_recv_start(uint32_t addr, size_t len);

/* After the DMA completes: make sure the CPU's next reads come from RAM, not from lines the core
 * may have fetched (speculatively, or by a stray read) during the transfer. */
void dma_recv_done(uint32_t addr, size_t len);
```

Why the alignment rule: invalidating a line that the buffer shares with another variable throws
away that variable's latest value, and cleaning it can write stale data over the buffer.

```sh
ctest --preset debug -L exercise -R dma_cache_maintenance --output-on-failure
```

<details><summary>Hint 1</summary>

Transmit needs one operation before the DMA starts. Receive needs one before and one after.
</details>
<details><summary>Hint 2</summary>

Before receiving, invalidate rather than clean: the buffer's old contents are about to be
replaced, and a clean would only waste time writing them back. Some code uses clean-and-invalidate
here, which is also correct for aligned buffers.
</details>
