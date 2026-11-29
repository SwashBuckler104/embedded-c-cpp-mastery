# 06 · Interview · Quiz: caches

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | A cache miss loads a whole line, not just the bytes that were asked for. |
| 2 | Traversing a C 2-D array column by column usually has worse locality than row by row. |
| 3 | In a direct-mapped cache, two addresses exactly one cache size apart map to the same set. |
| 4 | Making a cache more associative removes all misses for a sequential scan larger than the cache. |
| 5 | False sharing can slow programs down even though no data race exists. |
| 6 | Before a DMA engine transmits a buffer the CPU wrote through a write-back cache, the cache lines must be cleaned. |
| 7 | Invalidating the cache lines of a receive buffer once, before the DMA starts, is always enough. |
| 8 | A DMA buffer should start on a cache-line boundary and occupy whole lines. |
| 9 | Placing DMA buffers in a memory region the MPU marks as non-cacheable avoids cache maintenance for them. |
| 10 | The Cortex-M4 has a data cache in the core. |
| 11 | `volatile` makes the compiler bypass the data cache. |
| 12 | A write-through cache never has dirty lines. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

The Cortex-M7 is the first M-profile core with built-in caches; M4 parts may have a vendor flash
accelerator, which is not a data cache for SRAM.
</details>
<details><summary>Hint 2</summary>

`volatile` changes what the compiler emits, not what the memory system does. Cacheability is set
by the MPU or MMU memory attributes.
</details>
