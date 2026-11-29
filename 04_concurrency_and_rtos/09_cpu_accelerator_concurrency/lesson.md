# CPU-accelerator concurrency: DMA engines, descriptor rings, fences

## 1. Why it matters

A camera DMA, an image accelerator, a DSP or a GPU is another processor that shares memory with
your code, but it doesn't follow the C memory model, doesn't take your locks and often doesn't
see your caches. Robotics and vision pipelines are built from these hand-offs: sensor to memory
by DMA, CPU preprocessing, accelerator inference, results back. The bugs are the familiar
concurrency bugs (data read before it's ready, buffers reused while still in use, lost
completions), but the debugger stops only the CPU, so they're harder to see.

## 2. Mental model

```
   CPU                                  shared memory                       device
 ┌──────────┐  1. write job data       ┌──────────────────────────┐       ┌──────────┐
 │          │ ───────────────────────► │ job / descriptor / frame │ ◄──── │ 4. reads │
 │          │  2. barrier + cache clean│                          │       │   data   │
 │          │  3. hand over:           │ OWN / state / doorbell   │ ◄──── │          │
 │          │     OWN = DEVICE ───────►│                          │       │ 5. writes│
 │          │                          │ result                   │ ◄──── │  result  │
 │ 8. reads │ ◄─────────────────────── │ completion / fence value │ ◄──── │ 6. done  │
 │  result  │  7. sees done, barrier + │                          │       │          │
 └──────────┘     cache invalidate     └──────────────────────────┘       └──────────┘

 Ownership rule: at any moment, exactly one side may touch a buffer. The hand-off is ONE field,
 written last by the giver (release) and read first by the taker (acquire).
```

Between two threads, release/acquire atomics implement the hand-off. Between a CPU and a device,
the same protocol becomes a barrier (DMB/DSB, [03/09](../../03_memory_deep_dive/09_memory_barriers/lesson.md))
plus cache maintenance on a non-coherent system ([03/08](../../03_memory_deep_dive/08_caches/lesson.md)).
The examples and exercises here model the device as a thread or a step function, so the protocol
can be tested with ThreadSanitizer on a host.

## 3. Core concepts

### 3.1 Mailboxes and completion flags
The simplest interface is one job slot with a status word: CPU writes arguments, then status;
the device reads status, then arguments; results come back the same way (exercise 01). Each
transition belongs to one side, so plain release stores suffice; no compare-and-swap.

### 3.2 Descriptor rings
To keep a device busy, queue several jobs: a ring of descriptors, each with an ownership bit
([examples/descriptor_ring.c](examples/descriptor_ring.c)). The CPU fills a descriptor and flips
it to the device; the device processes descriptors in order and flips them back with a status.
Network controllers, DMA controllers with linked lists and accelerator command queues all work
this way. The trap: a descriptor the device has finished is "owned by the CPU" again but still
holds an unread result, so "full" must come from the CPU's own head and tail counters, not from
the ownership bits (exercise 03). A doorbell register write tells the device there's new work so
it doesn't have to poll.

### 3.3 Double buffering with a device that never waits
A circular DMA fills half A, then half B, then A again, with an interrupt at each boundary
([examples/ping_pong_buffers.c](examples/ping_pong_buffers.c)). The CPU processes one half while
the engine fills the other, and has until the engine finishes the *other* half to finish. A
hardware engine doesn't wait for software, so the code must detect when it's late, before reading
(drop stale blocks) and after (the block was overwritten while being read), and count the loss
instead of processing torn data (exercise 04).

### 3.4 Buffers belong to the device until its fence completes
Submitting a job isn't the device consuming its input: an asynchronous engine reads the buffer
later, when the job runs. Overwriting it before the job's completion is the CPU-device version of
a use-after-free (exercise 05). Each buffer needs to remember which job reads it, and reuse must
wait for that job. Pools of buffers with explicit owners make this systematic: camera, CPU,
accelerator and free are states, and each hand-off is a checked transition (exercise 07).

### 3.5 Timeline fences
Instead of a flag per job, number the jobs and have the device publish the last number it
completed ([examples/timeline_fence.cpp](examples/timeline_fence.cpp)). "Is job *n* done?" is one
acquire load and a comparison, any number of waiters can ask about any job, and nothing needs
resetting. Graphics and compute APIs expose this as timeline semaphores or fence values. With a
32-bit counter, compare modulo 2^32, by the sign of the difference, never with `>=` (exercise 06).

### 3.6 Polling, interrupts and waiting
Completion can be polled (lowest latency, burns the CPU), signalled by an interrupt (the ISR
gives a semaphore or notifies a task, [08 RTOS design](../08_rtos_design/lesson.md)), or both:
poll briefly, then sleep. On a single-core MCU, `WFI` with the completion interrupt enabled
replaces the spin. On a multicore SoC, `WFE`/`SEV` let one core wait cheaply for another.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| ownership bit written before the descriptor fields | the device reads a half-written job |
| reading results before checking (with acquire) that the job is done | stale or partial results |
| ring "full" decided by ownership bits | unread results overwritten |
| reusing an input buffer after submitting, before the job's fence | the device processes the next frame's data |
| a free-running DMA without overrun detection | torn blocks processed as valid data |
| `completed >= fence` on a wrapping counter | every wait hangs or passes wrongly after the wrap |
| no cache clean before the device reads, no invalidate before the CPU reads | stale data on non-coherent systems |
| DMA buffers that share a cache line with other data | maintenance on one corrupts the other |
| `volatile` alone for a CPU-device flag on a weakly ordered system | the flag can be seen before the data |
| busy-polling a completion flag in a high-priority task | starves everything below it |

## 5. MISRA / CERT lens

- MISRA C requires hardware access to be encapsulated and documented; keep the barrier,
  cache maintenance and register sequences for each hand-off in one small driver layer.
- Functional-safety standards ask for freedom from interference between the CPU and bus masters
  (DMA, accelerators): MPU or IOMMU (SMMU) regions limit what each master can write.
- **CERT C:** CON43-C (no data races: the hand-off field must be atomic or protected),
  MEM30-C (do not access freed memory, which includes a buffer the device still owns), and
  INT30-C (ensure unsigned operations do not wrap): the modular fence comparison wraps on purpose,
  which is well-defined in C, so document that it's intended.

## 6. Interview questions

1. **[CORE]** How do you hand a buffer to a DMA engine or accelerator safely?
   <details><summary>Answer</summary>

   Write the data, make it visible to the device (cache clean on a non-coherent system, then a
   barrier), and only then write the ownership bit or doorbell. Don't touch the buffer again until
   the device reports completion; then barrier, invalidate, and read.
   </details>
2. **[CORE]** What's a descriptor ring, and how does the CPU know when it's full?
   <details><summary>Answer</summary>

   A circular array of job descriptors in shared memory, each with an ownership field the CPU and
   device flip back and forth. The CPU tracks head (next to fill) and tail (next to reap); it's
   full when head − tail equals the ring size, because finished-but-unreaped descriptors still
   hold results.
   </details>
3. **[CORE]** How does double buffering work with a DMA, and how do you detect falling behind?
   <details><summary>Answer</summary>

   The DMA fills one half while the CPU processes the other, with an interrupt at each half.
   Track completed blocks with a counter: block *n* is intact only until block *n*+1 completes,
   so check the counter before processing (drop stale blocks) and after (discard a block
   overwritten while being read), and count the drops.
   </details>
4. What's a fence value or timeline semaphore?
   <details><summary>Answer</summary>

   A monotonically increasing counter: each submitted job gets the next value, and the device
   publishes the last value it completed. Waiting for job *n* is waiting until the counter
   reaches *n*. It replaces per-job flags and needs in-order completion (per queue).
   </details>
5. How do you compare sequence numbers that wrap around?
   <details><summary>Answer</summary>

   Subtract in unsigned arithmetic and test the sign of the difference: *a* is at or after *b* if
   `(a − b) mod 2^N` is less than 2^(N−1). Valid while the two are less than half the range
   apart. TCP sequence numbers and RTOS tick counters use the same rule.
   </details>
6. Polling or interrupts for completion?
   <details><summary>Answer</summary>

   Polling gives the lowest latency for short jobs but wastes the CPU and power; interrupts free
   the CPU but add entry and wake-up latency. Common practice: interrupt-driven, with an optional
   short poll for jobs known to finish in microseconds, and `WFI` instead of spinning when idle.
   </details>
7. Why can't you use a mutex between the CPU and an accelerator?
   <details><summary>Answer</summary>

   The device doesn't run your code: it can't take or release a lock. Coordination must be a
   protocol over memory it does understand: ownership bits, status registers, completion
   counters, with the CPU side ordering its accesses with barriers and cache maintenance.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [A one-job mailbox between the CPU and an accelerator](exercises/01_warmup_job_mailbox/README.md) |
| 02 | warm-up | quiz | [What goes where?](exercises/02_warmup_what_goes_where_quiz/README.md) |
| 03 | core | implement | [The CPU side of a descriptor ring](exercises/03_core_descriptor_ring/README.md) |
| 04 | core | implement | [Ping-pong buffers with a DMA that never waits](exercises/04_core_ping_pong_overrun/README.md) |
| 05 | core | find the bug | [The accelerator that processes the wrong frame](exercises/05_core_find_bug_buffer_reuse/README.md) |
| 06 | core | implement | [A timeline fence that survives wraparound](exercises/06_core_timeline_fence/README.md) |
| 07 | interview | implement | [Zero-copy buffer ownership for a camera pipeline](exercises/07_interview_zero_copy_ownership/README.md) |

```sh
cmake --preset tsan && cmake --build --preset tsan
ctest --preset tsan -L exercise -R _04_cpu_accelerator --output-on-failure
```

## 8. Further reading

- Linux kernel documentation, *Dynamic DMA mapping Guide* and *DMA API* (free): streaming versus
  coherent mappings and the ownership hand-offs (`dma_sync_*_for_cpu`/`_for_device`) that make
  non-coherent DMA correct.
- Linux kernel documentation, *memory-barriers.txt* (free): `dma_wmb()`/`dma_rmb()` and the
  descriptor-ownership example in the section on barriers for device I/O.
- Arm, application note *AN321: ARM Cortex-M Programming Guide to Memory Barrier Instructions*
  (free): which barriers DMA hand-offs need on each Cortex-M core.
- STMicroelectronics, application note *AN4839: Level 1 cache on STM32F7 Series and STM32H7
  Series* (free): cache maintenance and MPU settings for DMA buffers.
- Khronos Group, *Vulkan specification* (free): the chapter on synchronization, including timeline
  semaphores (core since Vulkan 1.2).
