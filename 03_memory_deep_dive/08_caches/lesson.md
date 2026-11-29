# Caches for the programmer: lines, locality, false sharing and DMA

## 1. Why it matters

A load that hits the L1 cache takes a few cycles; one that goes to DRAM takes hundreds. On a
Cortex-M7 or an application processor, the same algorithm can run several times faster just by
touching memory in a different order, and a DMA transfer can silently send or receive stale data
if software forgets the cache exists. Vision pipelines, sensor fusion and motor control on modern
SoCs are often limited by memory, not arithmetic.

## 2. Mental model

```
 CPU ── L1 D-cache (e.g. 16-64 KiB) ── L2 ── ... ── RAM          DMA engine ── RAM (bypasses caches)

 address split (16 KiB, 4-way, 32-byte lines: 128 sets):
   31                     12 11          5 4        0
   |         tag            | set index   | offset   |
                               │
         set 0x11: [way0 tag|data][way1][way2][way3]  ◄─ a line is the unit of transfer

 write-back cache: a write marks the line dirty; RAM is updated only on eviction or "clean"
 coherence (multicore): a write takes the line exclusively; other cores' copies are invalidated
```

Everything follows from three facts: memory moves in **lines**, a line can only live in its
**set**, and RAM and the cache can **disagree** until a line is written back or dropped.

## 3. Core concepts

### 3.1 Lines, sets and associativity
`sets = size / (line * ways)`. Addresses `size / ways` apart compete for the same set (exercise
01). Misses come in three kinds: **compulsory** (first touch), **capacity** (the working set is
bigger than the cache) and **conflict** (too many hot lines in one set). Associativity reduces
conflict misses; nothing but a smaller working set reduces capacity misses
([examples/locality_model.c](examples/locality_model.c), exercise 02).

### 3.2 Locality
**Spatial** locality uses the rest of each line you load: walk arrays in memory order (row by
row in C), use structs of arrays for fields processed together, and keep hot fields adjacent.
**Temporal** locality reuses data while it's still cached: process a tile of an image or matrix
completely before moving on (exercise 03). Strides of a power of two that equal the alias stride
are the worst case: a column walk of a 64 x 64 `int32_t` matrix misses on every access in a
4 KiB direct-mapped cache. Padding rows by one line fixes it.

### 3.3 False sharing
Two cores writing different variables in the same line force that line to bounce between their
caches on every write: correct results, terrible performance. Give each writer, and read-mostly
shared data, a line of its own with `alignas` ([examples/layout_for_caches.c](examples/layout_for_caches.c),
exercise 05). The same applies to SPSC queues: head and tail indices on separate lines (see
[04 Lock-free queues](../../04_concurrency_and_rtos/04_lock_free_queues/lesson.md)).

### 3.4 DMA and cache maintenance
DMA reads and writes RAM, not the cache. Before a DMA **transmit**, clean the buffer's lines
(write dirty data back). Before a DMA **receive**, invalidate them, so no dirty line is evicted
over the incoming data, and invalidate again after the transfer, because the core may have fetched
lines (speculatively, or through a stray access) while it ran (exercise 04). Buffers must be
line-aligned and a whole number of lines long, or maintenance corrupts the neighbours. The
alternative is to put DMA buffers in a region the MPU marks non-cacheable (or a tightly coupled
memory that isn't cached), trading CPU access speed for simplicity.

### 3.5 Microcontrollers
Cortex-M0 to M4 have no data cache in the core (vendors add flash accelerators and prefetch
buffers). The Cortex-M7 and M55/M85 have L1 instruction and data caches, configured through the
MPU's memory attributes and enabled by software at start-up (CMSIS `SCB_EnableDCache`). Code that
moves from an M4 to an M7 with DMA needs a cache audit.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| column-order traversal of a large row-major array | a miss per access instead of per line |
| arrays or rows whose size is a multiple of the alias stride | conflict misses in every set |
| per-core counters in one struct without padding | false sharing: cores stall on each other |
| DMA transmit without cleaning the cache | stale bytes on the wire |
| DMA receive without invalidating before and after | old data, or dirty lines written over new data |
| a DMA buffer sharing a line with another variable | that variable's updates lost on invalidate |
| expecting `volatile` to bypass the cache | it doesn't: cacheability is a memory attribute |
| timing benchmarks with a cold cache, or one run | numbers that don't represent the steady state |
| enabling the M7 D-cache late, after DMA is running | stale data during the transition |

## 5. MISRA / CERT lens

- MISRA C doesn't address caches; the relevant guidance is in functional-safety standards, which
  require the effects of caches on timing (worst-case execution time) and on shared data
  (coherence with DMA) to be analysed and controlled. Many safety designs disable caches or lock
  critical code and data into tightly coupled memory for predictability.
- `alignas` (C11) is the portable way to express line alignment; MISRA's rules on alignment
  conversions apply when casting buffers to wider types.
- **CERT C:** MEM35-C (allocate enough memory), which in this context means rounding DMA buffers
  up to whole cache lines.

## 6. Interview questions

1. **[CORE]** Why is traversing a 2-D array row by row faster than column by column in C?
   <details><summary>Answer</summary>

   C stores arrays row-major, so a row walk uses every byte of each cache line it loads
   (spatial locality) and the prefetcher recognises the stream. A column walk touches one element
   per line, and with a large power-of-two row size those lines conflict in the same sets and are
   evicted before the next column can use them.
   </details>
2. **[CORE]** What is false sharing, and how do you fix it?
   <details><summary>Answer</summary>

   Different cores write different variables that share a cache line, so the line ping-pongs
   between their caches through the coherence protocol. Fix it by aligning or padding each
   frequently written per-core variable (and read-mostly shared data) to its own line, or by
   batching updates in local variables.
   </details>
3. **[CORE]** What cache maintenance does a DMA transfer need on a Cortex-M7?
   <details><summary>Answer</summary>

   Transmit: clean the buffer's lines before starting. Receive: invalidate before starting (so no
   dirty line is written back over the data) and after completion (to drop lines fetched during
   the transfer). Buffers line-aligned and padded to whole lines. Or place buffers in a
   non-cacheable MPU region.
   </details>
4. What's the difference between write-back and write-through caches?
   <details><summary>Answer</summary>

   Write-through updates RAM on every write (simple coherence, more bus traffic). Write-back
   updates only the cache and marks the line dirty, writing RAM on eviction or clean (less traffic,
   but RAM can be stale, which is why DMA needs maintenance).
   </details>
5. How do you choose a tile size for a blocked algorithm?
   <details><summary>Answer</summary>

   Make each tile's working set (all the lines of the input and output tiles, plus anything else
   touched) fit comfortably in the cache level you target, usually L1, and make tile rows a whole
   number of lines. Then measure: associativity and alias strides can make a theoretically good
   size conflict.
   </details>
6. What are the three kinds of cache misses?
   <details><summary>Answer</summary>

   Compulsory (first access to a line), capacity (working set larger than the cache) and conflict
   (lines mapping to the same set evict each other even though the cache has room). Multicore adds
   coherence misses (a line invalidated by another core's write).
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Where does an address go in the cache?](exercises/01_warmup_address_split/README.md) |
| 02 | warm-up | predict the output | [Count the cache misses](exercises/02_warmup_predict_misses/README.md) |
| 03 | core | implement | [A cache-friendly matrix transpose](exercises/03_core_tiled_transpose/README.md) |
| 04 | core | implement | [Cache maintenance around DMA](exercises/04_core_dma_cache_maintenance/README.md) |
| 05 | core | find the bug | [Two cores, one cache line](exercises/05_core_find_bug_false_sharing/README.md) |
| 06 | interview | quiz | [Caches](exercises/06_interview_cache_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _03_caches --output-on-failure
```

## 8. Further reading

- Ulrich Drepper, *What Every Programmer Should Know About Memory* (2007, free): cache
  organisation, measured effects of access patterns, and multicore coherence.
- Randal E. Bryant and David R. O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd
  ed. (Pearson, 2016): the chapter on the memory hierarchy, including cache-friendly code and
  blocking.
- John L. Hennessy and David A. Patterson, *Computer Architecture: A Quantitative Approach*, 6th
  ed. (Morgan Kaufmann, 2017): the chapter on memory hierarchy design.
- Arm, *Cortex-M7 Technical Reference Manual* and *Cortex-M7 Devices Generic User Guide* (free):
  cache organisation and the cache maintenance operations.
- STMicroelectronics, application note *AN4839: Level 1 cache on STM32F7 Series and STM32H7
  Series* (free): DMA coherence, MPU attributes and maintenance examples.
