# `malloc` and `free` internals

## 1. Why it matters

Every RTOS heap (FreeRTOS `heap_1` to `heap_5`), every newlib `_sbrk`-backed `malloc` and
every custom allocator in a robotics stack is a variation of a few ideas: block headers,
free lists, a placement policy, splitting and coalescing. Knowing them explains why heaps
fragment, why allocation time isn't deterministic, and why embedded code avoids the heap after
initialisation (next lesson). "Design a memory allocator" is a standard systems interview.

## 2. Mental model

The heap is one contiguous region carved into **blocks**. Each block starts with a **header**
holding its size and an allocated bit. Sizes are multiples of 8, so the low bits are free for
flags. With a matching **footer** (a boundary tag), you can also walk backwards.

```
 heap (implicit free list, boundary tags):
 | pad | P:8/a | P:8/a | 48/a | payload 40 | 48/a | 32/f |  (free)  | 32/f | 64/a | ... | E:0/a |
         prologue        ^hdr  ^bp (8-aligned)   ^ftr  ^ free block           epilogue sentinel

 malloc(n):  asize = round_up(n + 8, 8), at least 16
             find a free block >= asize (placement policy)
             split it if the remainder can hold a minimum block
 free(bp):   clear the alloc bit (header + footer)
             coalesce with free neighbours, using the neighbours' tags:
               prev footer = word before my header;  next header = my bp + my size
```

Two kinds of waste:

```
 internal fragmentation: inside a block   malloc(1) -> 16-byte block: 15 bytes lost to rounding/tags
 external fragmentation: between blocks   [a][free 2K][a][free 2K][a] -> 4 KB free, a 3 KB request fails
```

Coalescing fights external fragmentation. Splitting and size classes trade it against internal
fragmentation. [examples/external_fragmentation.c](examples/external_fragmentation.c) shows a
heap that is half free and can't satisfy a 3 KB request.

## 3. Core concepts

### 3.1 Free-list organisations

| Organisation | malloc cost | Notes |
|---|---|---|
| Implicit list (walk all blocks) | O(all blocks) | simplest; exercises 03-07 |
| Explicit list (free blocks linked through their payloads) | O(free blocks) | min block grows to hold two pointers; exercise 08 |
| Segregated lists (one list per size class) | ~O(1) | dlmalloc, jemalloc and FreeRTOS-adjacent designs |
| TLSF (two-level segregated fit, bitmaps + `CLZ`) | O(1) bounded | popular in real-time systems |
| Buddy system (power-of-two splits) | O(log n) | trivial coalescing, high internal fragmentation |

### 3.2 Placement policy
- **First fit:** take the first block large enough. Fast to find, but fragments the front of
  the heap.
- **Next fit:** first fit starting where the last search ended.
- **Best fit:** take the smallest block large enough. Less waste per allocation, but a full scan
  and tiny leftover slivers (exercise 05).

### 3.3 Coalescing with boundary tags
Four cases: neither neighbour, next, previous or both free (exercise 04). Prologue and epilogue
blocks marked allocated remove every edge case. An optimisation is to drop footers from
*allocated* blocks and keep a "previous is allocated" bit in each header instead.

### 3.4 What `glibc` actually does
[examples/glibc_malloc_probe.c](examples/glibc_malloc_probe.c) measures it: 16-byte alignment,
a 32-byte minimum chunk (24 usable bytes), and `malloc(25)` gives 40 usable bytes. On top of
the core design, glibc adds per-thread caches (tcache), fast bins, and `mmap` for large
requests.

### 3.5 Why heaps are a problem on MCUs (preview of the next lesson)
- Allocation time depends on heap history, so it isn't bounded. That's bad for control loops
  and ISRs.
- External fragmentation grows over days of uptime and fails long after test.
- A general-purpose `malloc` isn't reentrant from ISRs, and needs a lock in an RTOS.
- Out-of-memory has no good recovery on a device without a user.
- FreeRTOS's answer is a menu: `heap_1` (allocate only, never free), `heap_2` (best fit, no
  coalescing), `heap_3` (wrapped libc malloc), `heap_4` (first fit with coalescing, which is
  this lesson's allocator), and `heap_5` (heap_4 across several memory regions).

## 4. Pitfalls and UB

| Bug | Effect | Caught by |
|---|---|---|
| Writing past a payload | corrupts the next block's header, so a later malloc/free crashes far away | ASan; an allocator checker (exercise 06) |
| Double free | the block goes on the free list twice, so two owners | ASan `attempting double-free` |
| Use after free | reads allocator metadata (free-list pointers) | ASan `heap-use-after-free` |
| `p = realloc(p, n)` | leaks `p` when realloc fails | review, static analysis |
| Storing words in a byte heap through `uint32_t *` | strict-aliasing violation | nothing; use `memcpy` as the exercises do |
| Assuming `malloc` alignment covers SIMD/DMA needs | misaligned buffers | `aligned_alloc` (`03_alignment`) |

## 5. MISRA / CERT lens

- **MISRA C:2012, Rule 21.3 area (dynamic memory).** The standard library's memory allocation
  and deallocation functions shall not be used. The rationale covers non-deterministic timing,
  fragmentation, unbounded failure modes, and the undefined behaviour of misuse (double free,
  use after free, freeing non-heap pointers). Projects that need dynamic allocation use a
  documented deviation and a bounded allocator (pools).
- **CERT C, MEM rules.** Free dynamically allocated memory when it's no longer needed. Don't
  access freed memory. Free only what was allocated, and only once. Allocate enough memory for
  an object, and check for allocation failure.

## 6. Interview questions

1. **[CORE]** How does `free()` know how many bytes to free?
   <details><summary>Answer</summary>

   The allocator stores the block size in a header just before the returned pointer.
   `free(p)` reads it at `p - header_size`. That's also why passing a pointer that `malloc`
   didn't return corrupts the heap.
   </details>
2. **[CORE]** What is the difference between internal and external fragmentation?
   <details><summary>Answer</summary>

   Internal: wasted space inside allocated blocks (rounding, tags, size classes). External:
   free memory split into pieces too small to satisfy a request, although the total would
   suffice.
   </details>
3. **[CORE]** Describe first fit, best fit and their trade-offs.
   <details><summary>Answer</summary>

   First fit takes the first big-enough block: fast, but fragments the low addresses. Best fit
   takes the smallest big-enough block: less immediate waste, but a full scan and many tiny
   unusable remainders. Segregated fits approximate best fit in near-O(1).
   </details>
4. **[CORE]** What are boundary tags and why do they matter?
   <details><summary>Answer</summary>

   A footer copying the header at the end of each block. It lets `free` find the previous
   block's size and state in O(1), which makes immediate coalescing in both directions cheap.
   </details>
5. **[CORE]** Design a simple allocator for a fixed memory region. Walk through malloc and free.
   <details><summary>Answer</summary>

   Header/footer tags with size and alloc bit, prologue and epilogue sentinels, an implicit or
   explicit free list, a first- or best-fit search, splitting when the remainder is at least
   the minimum block, and immediate coalescing on free. Discuss alignment, the minimum block
   size, thread or ISR safety (a lock or critical section), and a heap checker for debug
   builds. Exercises 03-08 build exactly this.
   </details>
6. Why is `malloc` usually forbidden after initialisation in embedded systems?
   <details><summary>Answer</summary>

   Non-deterministic time, fragmentation that shows up after long uptimes, failure that is hard
   to handle, and reentrancy (ISRs) plus locking (tasks). MISRA bans it. Use static allocation
   or fixed-block pools instead.
   </details>
7. What does a double free do to a free-list allocator?
   <details><summary>Answer</summary>

   The same block enters the free list twice, so two later mallocs return the same memory. The
   two owners then overwrite each other's data and the list pointers, and the corruption shows
   up later as a crash in unrelated code.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Pack and unpack block tags](exercises/01_warmup_block_tags/exercise.c) |
| 02 | warm-up | implement | [From request to block size](exercises/02_warmup_block_size/exercise.c) |
| 03 | core | implement | [Implicit free list, first fit (part 1)](exercises/03_core_implicit_list_first_fit/exercise.c) |
| 04 | core | implement | [Immediate coalescing (part 2)](exercises/04_core_coalescing/exercise.c) |
| 05 | core | implement | [First fit vs best fit (part 3)](exercises/05_core_best_fit/exercise.c) |
| 06 | core | implement | [A heap consistency checker (part 4)](exercises/06_core_heap_checker/exercise.c) |
| 07 | interview | implement | [realloc that avoids copying (part 5)](exercises/07_interview_realloc/exercise.c) |
| 08 | interview | implement | [An explicit free list (part 6)](exercises/08_interview_explicit_free_list/exercise.c) |

## 8. Further reading

- Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Section 9.9
  "Dynamic Memory Allocation", which includes a complete implicit-list allocator. The malloc
  lab is the inspiration for this exercise series.
- Kernighan & Ritchie, *The C Programming Language*, 2nd ed., Section 8.7 "Example - A Storage
  Allocator".
- Paul R. Wilson et al., "Dynamic Storage Allocation: A Survey and Critical Review" (1995).
- M. Masmano et al., "TLSF: a New Dynamic Memory Allocator for Real-Time Systems" (ECRTS 2004).
- Richard Barry and the FreeRTOS team, *Mastering the FreeRTOS Real Time Kernel* (FreeRTOS
  Kernel Book), Chapter 3 "Heap Memory Management" (free online).
