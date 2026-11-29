# 02 · Warm-up · Quiz: what goes where?

**Type:** quiz · **Time:** 10 min

A Cortex-M7 with a data cache shares buffers with a DMA engine that is **not** cache-coherent. For
each step, pick what must happen at that point. Write `<n> <letter>` per line in
[`answer.txt`](answer.txt).

**A** clean (write back) the buffer's cache lines · **B** invalidate the buffer's cache lines ·
**C** DMB · **D** DSB · **E** nothing extra is needed · **F** release store (C11) ·
**G** acquire load (C11)

| # | Step |
|---|---|
| 1 | The CPU has filled a transmit buffer in cacheable RAM and is about to start a DMA transfer from it. |
| 2 | The CPU is about to start a DMA transfer *into* a receive buffer in cacheable RAM. |
| 3 | The DMA-complete interrupt for that receive has fired; the CPU is about to read the buffer. |
| 4 | The descriptor (in non-cacheable RAM) has been written; next is the write to the engine's doorbell register. |
| 5 | A receive buffer lives in a region the MPU marks non-cacheable. The DMA-complete interrupt has fired; the CPU is about to read the buffer. |
| 6 | The CPU is about to execute `WFI` to sleep until the DMA-complete interrupt, and the last instruction before it wrote the DMA start register. |
| 7 | Two cores share a ring of descriptors in coherent memory, written with C11 atomics: the producer has filled a descriptor and now sets its "ready" field. |
| 8 | The consumer core sees "ready" set and is about to read the descriptor's fields. |

<details><summary>Hint 1</summary>

Cache maintenance is about data the core and the DMA engine see differently: dirty lines the DMA
can't see (transmit), and stale lines the core would keep reading (receive).
</details>
<details><summary>Hint 2</summary>

Normal memory followed by a Device-memory write that announces it: what orders the two?
</details>
<details><summary>Hint 3</summary>

Between cores in coherent memory, the C11 memory model is the right tool; the compiler emits the
barriers.
</details>
