# Lock-free queues: SPSC rings, DMA regions, triple buffers

## 1. Why it matters

Data flows from interrupts to tasks constantly: UART bytes, ADC blocks, CAN frames, IMU
samples, camera lines. An ISR can't block, can't take a mutex, and shouldn't mask interrupts
for long. The single-producer single-consumer (SPSC) ring buffer, its zero-copy DMA variant
and the triple buffer are the standard, wait-free answers. You'll be asked to write one on a
whiteboard and defend every memory order in it.

## 2. Mental model

```
 SPSC ring (capacity 8, free-running indices)
                tail=6 (consumer owns)    head=11 (producer owns)
 buf:  [ 8 | 9 |10 | . | . | . | 6 | 7 ]    slot = index & 7
             ^ head&7 = 3: next write          ^ tail&7 = 6: next read
 count = head - tail = 5      full: count == 8      empty: head == tail

 producer (ISR)                         consumer (task)
   t = tail.load(acquire)  <----------    tail.store(t+1, release)   "slot freed"
   buf[h & 7] = v
   head.store(h+1, release) --------->    h = head.load(acquire)     "slot filled"
                                          v = buf[t & 7]
```

Why it's safe without locks: each index has **exactly one writer**. The producer only writes
`head` and slots it owns, and the consumer only writes `tail`. There are no read-modify-writes
on shared variables, so there's nothing to race on. The release/acquire pairs carry the slot
contents across, and the indices on separate cache lines avoid false sharing on multicores.

| Structure | Producers/consumers | Semantics | Progress | Typical use |
|---|---|---|---|---|
| SPSC ring | 1 / 1 | FIFO, may be full | wait-free both sides | ISR → task byte or sample streams |
| SPSC byte ring with regions | 1 / 1 | FIFO, zero-copy contiguous spans | wait-free | DMA receive and transmit |
| Overwriting history ring | 1 / 1 (or single-threaded) | keeps the newest N | wait-free | fault logs, flight recorder |
| Triple buffer | 1 / 1 | latest value only | wait-free | planner → controller, frame buffers |
| MPSC / MPMC queue | many | FIFO | lock-free (CAS) | thread pools, multiple ISRs |

## 3. Core concepts

### 3.1 Free-running indices
Never wrap `head` or `tail` at the capacity. Let them count up to 2^32 and wrap naturally. With a
power-of-two capacity, `head - tail` is always the fill level (unsigned arithmetic), all slots
are usable, and full is distinguishable from empty. The older design wraps the indices and
keeps one slot empty. [examples/spsc_ring.c](examples/spsc_ring.c) runs 500,000 items through
a 256-slot ring and also checks the index overflow case.

### 3.2 The memory orders, one by one
- The producer reads its own `head`: relaxed (nobody else writes it).
- The producer reads `tail`: **acquire**, so the consumer's read of that slot is complete before
  we overwrite it.
- The producer stores `head + 1`: **release**, so the slot contents are visible before the slot
  is announced.
- The consumer side mirrors this.

Remove any one and exercise 06's ThreadSanitizer run reports a data race. x86 won't show the bug at run time, but ARM
multicore will.

### 3.3 C++ template version
[examples/spsc_queue_template.cpp](examples/spsc_queue_template.cpp): `SpscQueue<T, N>` with a
`static_assert` on the power-of-two capacity, inline storage and `alignas(64)` indices.

### 3.4 False sharing
[examples/false_sharing.cpp](examples/false_sharing.cpp): two threads increment *different*
counters. On one cache line it typically runs several times slower than on separate lines,
purely because of layout. Put independently written hot variables on separate cache lines.
On a single-core MCU this doesn't matter.

### 3.5 Zero-copy regions for DMA
A DMA engine needs one contiguous span. The byte ring hands out "the free space up to the end of
the array". After the transfer completes, commit `n` bytes with a release store (exercise 05).
On a Cortex-M7, invalidate the cache over the region before the CPU reads DMA-written data
(`03_memory_deep_dive/08_caches`).

### 3.6 Latest-value semantics: the triple buffer
When the consumer wants the newest state rather than every state (control loops, displays),
a queue is wrong. Three slots and one atomic exchange give a wait-free "publish latest" and
"read latest" (exercise 07).

### 3.7 Embedded notes
- On single-core Cortex-M the atomics compile to plain `LDR`/`STR` with compiler ordering, so the
  same source is correct and free.
- An ISR that finds the ring full must not wait. Count an overrun and drop.
- Several ISRs at *different* priorities pushing into one ring is multi-producer. Use a ring per
  ISR, or a short critical section.

## 4. Pitfalls and UB

| Mistake | Consequence | Caught by |
|---|---|---|
| Relaxed index publication | consumer reads stale slot data (ARM) | TSan `data race` |
| Plain `int` indices shared between threads | data race (UB) | TSan |
| Wrapped indices with no spare slot | full and empty look identical | tests at full capacity |
| Non-power-of-two capacity with free-running indices | `head % N` jumps at 2^32 wrap | wrap tests |
| Producer and consumer indices on one cache line | false sharing slowdown | profiling |
| Two producers on an SPSC ring | slot claimed twice | stress tests, review |
| Waiting inside an ISR when full | blocks the system | review |

## 5. MISRA / CERT lens

- **MISRA C:2023** (concurrency) requires shared objects such as the indices to be accessed
  atomically or under synchronisation. A lock-free ring with `_Atomic` indices and plain slot
  data relies on happens-before through acquire/release, which should be documented in the
  design and reviewed.
- MISRA C's essential-type rules (10.x) want `head - tail` and `& (N - 1)` done on unsigned
  types. The free-running design depends on unsigned wrap-around, which is defined, but document
  that it's intentional.
- **CERT C, CON rule.** Don't assume operations on different shared variables are ordered without
  memory orders or fences.

## 6. Interview questions

1. **[CORE]** Implement a lock-free SPSC queue. Why does it need no locks or CAS?
   <details><summary>Answer</summary>

   Each index has a single writer (the producer owns `head`, the consumer owns `tail`), so there
   are no shared read-modify-writes. Use acquire loads of the other side's index and release
   stores of your own. See exercise 03.
   </details>
2. **[CORE]** How do you tell full from empty in a ring buffer?
   <details><summary>Answer</summary>

   Free-running indices and a power-of-two capacity: empty when `head == tail`, full when
   `head - tail == N`. Alternatively wrap the indices and sacrifice one slot, or keep a separate
   count (which then needs synchronisation itself).
   </details>
3. **[CORE]** Which memory orders does an SPSC queue need, and why?
   <details><summary>Answer</summary>

   Producer: acquire on `tail` (the slot is really free) and release on `head` (the data is
   visible before the slot is announced). Consumer: acquire on `head` and release on `tail`. Own
   indices can be loaded relaxed.
   </details>
4. Why `alignas(64)` on the indices?
   <details><summary>Answer</summary>

   To prevent false sharing: producer and consumer write different variables, but on one cache
   line every write invalidates the other core's copy. It's irrelevant on a single-core MCU.
   </details>
5. How would you feed a UART DMA receive into a ring buffer?
   <details><summary>Answer</summary>

   Expose the largest contiguous free region, point the DMA at it, and on completion (or on the
   idle-line interrupt plus the DMA counter) commit the received count. On an M7, invalidate the
   cache over the region first. See exercise 05.
   </details>
6. **[CORE]** Queue vs triple buffer: when do you use which?
   <details><summary>Answer</summary>

   A queue when every item matters (bytes, events, commands). A triple buffer when only the
   newest value matters (setpoints, estimates, frames). It never blocks, never backs up, and
   skips stale data.
   </details>
7. Can two ISRs share one SPSC ring as producers?
   <details><summary>Answer</summary>

   Not safely, if one can preempt the other: they could claim the same slot. Use one ring per
   producer, or a short critical section, or an MPSC design with CAS on `head`.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Ring buffer with free-running indices](exercises/01_warmup_ring_buffer/exercise.c) |
| 02 | warm-up | implement | [Overwriting history buffer](exercises/02_warmup_ring_overwrite/exercise.c) |
| 03 | core | implement | [Lock-free SPSC queue: ISR to task](exercises/03_core_spsc_queue_c11/exercise.c) |
| 04 | core | implement (C++) | [Generic SPSC queue](exercises/04_core_spsc_queue_cpp/exercise.cpp) |
| 05 | core | implement | [Zero-copy bulk access for DMA](exercises/05_core_spsc_bulk_dma/exercise.c) |
| 06 | interview | find the bug (C++) | [The SPSC queue that works on x86](exercises/06_interview_find_bug_spsc_ordering/exercise.cpp) |
| 07 | interview | implement | [Wait-free triple buffer](exercises/07_interview_triple_buffer/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Anthony Williams, *C++ Concurrency in Action*, 2nd ed. (Manning), Chapter 7 "Designing
  lock-free concurrent data structures".
- Paul E. McKenney, *Is Parallel Programming Hard, And, If So, What Can You Do About It?*
  (free): the chapters on data ownership and on memory ordering.
- Ulrich Drepper, *What Every Programmer Should Know About Memory* (free): the sections on
  cache coherency and false sharing.
- Jeff Preshing, "An Introduction to Lock-Free Programming" (preshing.com).
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on circular
  buffers and interrupt-driven I/O.
