# Why embedded avoids the heap: pools, arenas, stacks and slabs

## 1. Why it matters

A drone flight controller or a motor drive runs for months. A general-purpose heap there
brings three risks nobody can test away: allocation time that depends on history (bad for a
1 kHz loop), fragmentation that fails a request after days of uptime, and an out-of-memory
condition with no user to report to. MISRA bans the standard heap for these reasons. The
replacement isn't "no dynamic memory", it's **deterministic** allocators whose worst case is
known at design time.

## 2. Mental model

Each allocator constrains the allocation pattern in exchange for O(1) operations and zero
external fragmentation:

```
 BUMP ARENA (free all at once)            STACK ALLOCATOR (LIFO free to a marker)
 [obj][obj][pad][obj|        free    ]    [frame A][frame B][frame C|   free   ]
                     ^ used                         ^ marker taken here, release -> top returns

 FIXED-BLOCK POOL (any order, one size)   SLAB / SIZE CLASSES (several pools)
 head -> [B3|next] -> [B0|next] -> NULL   16B: [][][][][][][][]  32B: [][][][]  64B: [][]  128B: []
 alloc = pop head, free = push            alloc(20) -> 32B class; free(p) -> class by address range
 next pointer stored INSIDE free blocks
```

| Allocator | Alloc | Free | External frag. | Internal frag. | Typical use |
|---|---|---|---|---|---|
| Static allocation | link time | never | none | none | the default for everything sized at design time |
| Init-then-freeze heap | O(1) bump | never | none | rounding | buffers sized from configuration at boot |
| Bump arena | O(1) | reset all | none | alignment padding | per-cycle scratch (control loop, image frame) |
| Stack allocator | O(1) | O(1) to a marker | none | padding | nested processing stages |
| Fixed-block pool | O(1) | O(1) | none | block − object | messages, packets, events |
| Slab (size classes) | O(1) | O(1) | none | < 2× (power-of-two classes) | mixed object sizes |
| General heap | O(n) or bounded (TLSF) | O(1) with coalescing | yes | headers, rounding | avoid after init |

## 3. Core concepts

### 3.1 Static first
The best allocator is the linker. `static msg_t s_queue_storage[QUEUE_DEPTH];` costs nothing
at run time, shows up in the map file, and can't fail. FreeRTOS supports this fully: every
`xQueueCreateStatic`/`xTaskCreateStatic` takes caller-provided storage (`04_concurrency_and_rtos`).

### 3.2 Init-then-freeze
Allocate during initialisation, when sizes come from configuration, then forbid further
allocation. Any later call is a design error that must fail loudly
([examples/init_then_freeze.c](examples/init_then_freeze.c)).

### 3.3 Arenas for per-cycle scratch
[examples/arena_per_frame.c](examples/arena_per_frame.c): reset the arena at the start of every
cycle, and all temporaries vanish in O(1). Alignment is applied to the *address*. Exhaustion is
a `NULL` you can test for.

### 3.4 Fixed-block pools with an in-place free list
A free block's first bytes store the pointer to the next free block, so there's no metadata
array. LIFO reuse keeps recently used blocks in cache. Read and write the link with `memcpy`
(the block is just bytes). Add an ownership bitmap and poisoning (exercise 04) when you need
misuse detection.

### 3.5 Slabs: pools by size class
Route each request to the smallest class that fits. Route frees by the address range they fall
in. That's kmalloc's model, and what RTOS "memory partition" APIs provide.

### 3.6 C++: typed pools and RAII
[examples/object_pool.cpp](examples/object_pool.cpp): raw aligned storage per slot,
**placement new** to begin each object's lifetime, an **explicit destructor call** to end it,
and an RAII handle that returns the slot automatically. Exercise 06 builds it. Module 05 covers
`std::pmr` memory resources, which plug the same idea into standard containers.

### 3.7 ISR and task sharing
A pool used from an ISR and a task needs its list update in a critical section that saves and
restores the interrupt state (exercise 07). Mutexes are not allowed in ISRs. A lock-free CAS
pool runs into the ABA problem (`04_concurrency_and_rtos/03_atomics`).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| Block size smaller than a pointer | the in-place free list overwrites neighbouring blocks |
| Forgetting alignment of the backing array or block size | misaligned objects: UBSan `alignment`, faults on M0 |
| Double free into an in-place list | the block is listed twice, so two owners later |
| Using a pool object after returning it | overwrites the free-list link, so the pool corrupts |
| Critical section that re-enables interrupts unconditionally | breaks callers that already disabled them |
| Arena pointer kept across a reset | silently aliased by the next cycle's allocations |
| Placement new without a matching destructor call (C++) | leaked resources owned by the object |

## 5. MISRA / CERT lens

- **MISRA C:2012, dynamic memory (Rule 21.3 area).** The library heap functions are not used.
  Fixed pools built on static arrays aren't "dynamic memory" in the standard library sense, but
  projects still document their deterministic behaviour and worst-case sizing.
- MISRA C's rules on pointer arithmetic (18.x) and pointer conversions (11.x) apply inside every
  allocator. Keep the arithmetic within the backing array and convert through `void *`
  deliberately.
- **MISRA C++:2023** restricts dynamic memory similarly, and expects RAII ownership when a
  resource must be managed.
- **CERT C, MEM rules.** Allocate and free in the same module or abstraction. Don't free twice.
  Don't access memory after returning it.

## 6. Interview questions

1. **[CORE]** Why do embedded systems avoid `malloc` after initialisation?
   <details><summary>Answer</summary>

   Non-deterministic allocation time, external fragmentation that grows with uptime,
   out-of-memory failures that are hard to handle or test, and reentrancy (not usable from
   ISRs, needs locking with an RTOS). Coding standards (MISRA) forbid it. Use static allocation
   or deterministic pools instead.
   </details>
2. **[CORE]** Implement a fixed-block memory pool. What are its complexity and trade-offs?
   <details><summary>Answer</summary>

   Carve a static array into equal blocks and thread a free list through them (the next pointer
   lives inside each free block). alloc pops the head, free pushes, both O(1), with no external
   fragmentation. The cost is internal fragmentation (every object takes a whole block) and
   choosing the block count up front.
   </details>
3. **[CORE]** What is an arena (bump) allocator, and when is it ideal?
   <details><summary>Answer</summary>

   A pointer that only moves forward. Allocate by aligning and adding, free everything at once
   with a reset. Ideal for per-cycle or per-request scratch memory whose lifetime ends at a
   known point, such as one control-loop iteration or one image frame.
   </details>
4. **[CORE]** How do you make a pool usable from both an ISR and a task?
   <details><summary>Answer</summary>

   Protect the free-list update with a short critical section that saves and restores the
   interrupt mask (PRIMASK/BASEPRI, or `taskENTER_CRITICAL_FROM_ISR`). It must be nest-safe
   and minimal. Mutexes can't be used in ISRs. Lock-free alternatives must solve ABA.
   </details>
5. How would you detect a double free in a pool?
   <details><summary>Answer</summary>

   Keep an ownership bitmap (one bit per block): free checks that the bit is set, then clears
   it. Also validate the pointer range and block alignment, and poison freed blocks to catch
   use-after-free.
   </details>
6. What does FreeRTOS's `heap_1` do, and why is it often the right choice?
   <details><summary>Answer</summary>

   It allocates by bumping a pointer and can never free. Deterministic and tiny, it suits
   systems that create all tasks, queues and semaphores at start-up and never delete them,
   which is the recommended architecture. `configSUPPORT_STATIC_ALLOCATION` removes even that.
   </details>
7. C++: what are placement new and an explicit destructor call for?
   <details><summary>Answer</summary>

   Placement new constructs an object in storage you already own (a pool slot) without
   allocating. The explicit destructor call ends its lifetime without freeing the storage.
   Together they let a pool manage object lifetimes independently of memory.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [A bump arena](exercises/01_warmup_bump_arena/exercise.c) |
| 02 | warm-up | implement | [A stack allocator with markers](exercises/02_warmup_stack_allocator/exercise.c) |
| 03 | core | implement | [Fixed-block pool, in-place free list](exercises/03_core_fixed_block_pool/exercise.c) |
| 04 | core | implement | [A pool that catches double frees](exercises/04_core_hardened_pool/exercise.c) |
| 05 | core | implement | [A slab allocator with size classes](exercises/05_core_slab_size_classes/exercise.c) |
| 06 | interview | implement (C++) | [A typed object pool](exercises/06_interview_cpp_object_pool/exercise.cpp) |
| 07 | interview | implement | [A pool shared by an ISR and a task](exercises/07_interview_isr_safe_pool/exercise.c) |

## 8. Further reading

- Richard Barry and the FreeRTOS team, *Mastering the FreeRTOS Real Time Kernel* (FreeRTOS
  Kernel Book), Chapter 3 "Heap Memory Management" (heap_1 to heap_5, static allocation).
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the chapter on memory
  management.
- Bruce Powel Douglass, *Design Patterns for Embedded Systems in C*: the patterns on static
  and pooled allocation.
- Christopher Kormanyos, *Real-Time C++*: the chapters on custom allocators and static memory
  in C++.
- Jeff Bonwick, "The Slab Allocator: An Object-Caching Kernel Memory Allocator" (USENIX 1994).
