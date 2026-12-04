# Atomics and the memory model

## 1. Why it matters

Lock-free queues between an ISR and a task, sequence locks for sensor state, reference-counted
zero-copy buffers and double-buffered configurations all rest on C11/C++11 atomics and their
memory orders. Getting the order wrong produces bugs that never show up on x86 and appear
on the first multicore ARM board. Interviewers use this topic to separate engineers who have
built concurrent systems from those who have only used locks.

## 2. Mental model

Two separate questions:

1. **Atomicity**: is an operation on *this object* indivisible? Every atomic operation is, even
   `relaxed`.
2. **Ordering**: what does it guarantee about *other* memory accesses around it? That's what the
   `memory_order` argument controls.

Why ordering needs controlling: compilers reorder independent accesses, and CPUs reorder
through store buffers, out-of-order execution and weakly ordered caches.

```
 core 0                    core 1            store buffers let each core's store sit
 x = 1   -> [store buf]    y = 1 -> [buf]    locally while its next load reads old
 r1 = y  (reads 0)         r2 = x (reads 0)  memory: r1 == r2 == 0 is possible
                                             (unless seq_cst forbids it)
```

The orders, weakest to strongest:

| Order | Guarantee | Typical use | x86 cost | ARMv8 cost |
|---|---|---|---|---|
| `relaxed` | atomic, plus one modification order per object; nothing else | counters, statistics | plain op | plain op |
| `release` (stores) | earlier reads and writes can't move after it | publishing data | plain `MOV` | `STLR` |
| `acquire` (loads) | later reads and writes can't move before it | consuming published data | plain `MOV` | `LDAR` |
| `acq_rel` (RMW) | both | refcount decrement, CAS on queue indices | `LOCK`-prefixed op | `LDAXR`/`STLXR` |
| `seq_cst` (default) | acq_rel, plus one global total order of all seq_cst operations | Dekker-style flags, when in doubt | `XCHG` / `MFENCE` for stores | `STLR`/`LDAR` + more |

The core rule: if an **acquire** load reads the value written by a **release** store, then
everything before the store **happens-before** everything after the load. Plain, non-atomic
data published this way is race-free.

```
 producer                               consumer
   buf[0..63] = samples;   (plain)
   flag.store(1, release) ----------->  if (flag.load(acquire) == 1)
                       synchronises-with    sum(buf[0..63]);   (plain, guaranteed to see samples)
```

## 3. Core concepts

### 3.1 Message passing with release/acquire
[examples/message_passing.c](examples/message_passing.c) passes a 64-sample block between
threads 2,000 times with only a flag, release and acquire, and verifies every block. The same
code compiles to plain loads and stores on single-core Cortex-M. There the ordering constrains
the compiler, and on multicore parts it also emits `DMB`.

### 3.2 seq_cst vs acquire/release: the store-buffering litmus test
[examples/store_buffering_litmus.cpp](examples/store_buffering_litmus.cpp) runs
`x=1; r1=y` against `y=1; r2=x` 50,000 times. With `seq_cst`, `(0, 0)` never occurs (the program
checks it). With release/acquire, it occurred thousands of times per run on a typical x86
machine. Algorithms that need "my store is visible before my load" (Dekker, Peterson,
some hazard-pointer schemes) need `seq_cst`.

### 3.3 Compare-and-swap loops
[examples/cas_and_lock_freedom.cpp](examples/cas_and_lock_freedom.cpp):

```cpp
T cur = a.load(relaxed);
while (!a.compare_exchange_weak(cur, f(cur))) { /* cur was refreshed; recompute */ }
```

`weak` may fail spuriously on LL/SC machines (ARM `LDREX`/`STREX`, RISC-V `LR`/`SC`), so use it in
loops. Use `strong` when a spurious failure would be expensive to handle.

### 3.4 Lock-free is not always available
`std::atomic<T>::is_always_lock_free` and `atomic_is_lock_free()` say whether the hardware does it
directly. A 24-byte struct isn't lock-free (libatomic uses a hidden lock). On **Cortex-M0/M0+**
nothing is lock-free beyond plain loads and stores, because ARMv6-M has no exclusive-access
instructions. Atomic RMWs there become interrupt-masking library calls, which are fine in tasks
but must be understood before using them in ISRs. Cortex-M3/M4/M7 have `LDREX`/`STREX` for 8-,
16- and 32-bit values.

### 3.5 The ABA problem
CAS compares *values*. If a value goes A → B → A between your load and your CAS, the CAS
succeeds although the structure changed underneath (exercise 07). Fixes: a version tag in the
same word (a double-width CAS), LL/SC (which tracks writes, not values), or safe memory
reclamation (hazard pointers, epochs) so a node can't be reused while someone may still read it.

### 3.6 Fences, and a tooling caveat
`atomic_thread_fence(release)` before relaxed stores, and `atomic_thread_fence(acquire)` after
relaxed loads, give the same guarantees as release and acquire operations, and seqlocks use them
(exercise 04). **ThreadSanitizer doesn't model standalone fences**, so code that relies on a
fence to order *plain* data shows false race reports. Prefer ordered operations (`acq_rel` on
the RMW) where possible, as in exercise 05.

### 3.7 Progress guarantees
- **Blocking**: a stalled thread can stop everyone (locks).
- **Lock-free**: some thread always makes progress (CAS loops).
- **Wait-free**: every thread finishes in a bounded number of its own steps (an SPSC ring
  buffer's push and pop, single atomic RMWs). That's what ISRs and hard real-time paths want.

## 4. Pitfalls and UB

| Mistake | Consequence | Caught by |
|---|---|---|
| Relaxed flag publishing plain data | consumer sees the flag but stale data (ARM) | TSan `data race` |
| Plain (non-atomic) access to an object that is also accessed atomically elsewhere | data race | TSan |
| Check-then-store instead of CAS | lost updates | stress tests (exercise 01) |
| Load-then-store instead of `fetch_sub` for refcounts | double destroy or leak | TSan, tests |
| ABA in pointer or index CAS | corrupted lists, double allocation | stress tests, tags |
| Assuming 64-bit or struct atomics are lock-free | hidden locks, not ISR-safe | `is_always_lock_free` |
| Relying on fences with TSan | false positives | understand the limitation |

## 5. MISRA / CERT lens

- **MISRA C:2023** (concurrency additions) requires objects shared between threads to be atomic
  or protected, and restricts how C11 atomics and `<stdatomic.h>` facilities are used, for
  example avoiding the generic functions on non-atomic objects.
- **MISRA C++:2023** has similar guidance for `std::atomic`, and discourages
  `memory_order_relaxed` and other weak orderings unless justified and reviewed.
- **CERT C, CON rules.** Ensure that atomic operations used as a group (check-then-act) are
  themselves atomic. Use `atomic_compare_exchange_weak` only in loops. Don't assume operations on
  different atomic objects are ordered without appropriate memory orders.

## 6. Interview questions

1. **[CORE]** Explain memory_order relaxed, acquire, release and seq_cst.
   <details><summary>Answer</summary>

   Relaxed is atomic with no ordering of other accesses. Release (on stores) stops earlier
   accesses moving after the store. Acquire (on loads) stops later accesses moving before the
   load. An acquire that reads a release creates happens-before. seq_cst adds one total order
   over all seq_cst operations, which forbids the store-buffering outcome.
   </details>
2. **[CORE]** How do you publish a buffer from one thread to another without a lock?
   <details><summary>Answer</summary>

   Write the buffer with plain stores, then store a flag or pointer with release. The reader
   loads the flag with acquire, and if it sees the new value it may read the buffer. Then hand
   it back the same way (or use a ring of buffers).
   </details>
3. **[CORE]** What is a compare-and-swap loop? What is the ABA problem?
   <details><summary>Answer</summary>

   Load the current value, compute a new one, CAS it in, and retry on failure with the refreshed
   value. ABA: the value changes A → B → A between the load and the CAS, so the CAS wrongly
   succeeds. Fix it with a version tag (double-width CAS), LL/SC, or safe memory reclamation.
   </details>
4. **[CORE]** Lock-free vs wait-free?
   <details><summary>Answer</summary>

   Lock-free means some thread always progresses (no deadlock, but individual threads may
   starve in CAS retries). Wait-free means every operation completes in a bounded number of
   steps. SPSC rings and single fetch-adds are wait-free.
   </details>
5. Why use `acq_rel` (or release plus an acquire fence) for a refcount decrement but relaxed for
   the increment?
   <details><summary>Answer</summary>

   The increment happens while you already hold a reference, so nothing depends on its ordering.
   The decrement must publish this owner's writes (release), and the last owner must see
   everyone's writes before destroying the object (acquire).
   </details>
6. **[CORE]** Are atomics lock-free on a Cortex-M0? On a Cortex-M4?
   <details><summary>Answer</summary>

   M0 (ARMv6-M): only plain aligned loads and stores. No `LDREX`/`STREX`, so RMW atomics use
   library calls that mask interrupts. M4 (ARMv7-M): 8/16/32-bit RMWs are lock-free through
   `LDREX`/`STREX`. 64-bit RMWs aren't.
   </details>
7. Why might code that's correct on x86 fail on ARM?
   <details><summary>Answer</summary>

   x86 (TSO) only reorders store→load, so missing release/acquire is often harmless in hardware,
   though the compiler can still reorder. ARM and RISC-V reorder much more (load→load,
   store→store), so a relaxed flag can be seen before the data.
   </details>
8. What does a seqlock trade off?
   <details><summary>Answer</summary>

   Readers never block the writer and take no lock (cheap, scalable). But readers retry when they
   overlap a write, can starve under continuous writes, and the payload must be read with
   atomic, possibly torn and then discarded, accesses. It suits frequently read, periodically
   written state.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Min/max with compare-and-swap](exercises/01_warmup_cas_min_max/exercise.c) |
| 02 | warm-up | implement | [A test-and-set spinlock](exercises/02_warmup_spinlock/exercise.c) |
| 03 | core | implement (C++) | [Publish a configuration by pointer](exercises/03_core_publish_pointer/exercise.cpp) |
| 04 | core | implement | [A sequence lock for a pose estimate](exercises/04_core_seqlock/exercise.c) |
| 05 | core | implement (C++) | [Reference counting with the right orders](exercises/05_core_atomic_refcount/exercise.cpp) |
| 06 | interview | quiz | [Memory orders](exercises/06_interview_memory_order_quiz/exercise.c) |
| 07 | interview | implement | [A lock-free stack and the ABA problem](exercises/07_interview_lock_free_stack_aba/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Anthony Williams, *C++ Concurrency in Action*, 2nd ed. (Manning), Chapter 5 "The C++ memory
  model and operations on atomic types" and Chapter 7 "Designing lock-free concurrent data
  structures".
- Jeff Preshing, preshing.com: "Acquire and Release Semantics", "Memory Barriers Are Like
  Source Control Operations", "Memory Reordering Caught in the Act".
- Paul E. McKenney, *Is Parallel Programming Hard, And, If So, What Can You Do About It?*
  (free): the appendix on memory barriers, and the chapter on deferred processing (RCU).
- Maurice Herlihy and Nir Shavit, *The Art of Multiprocessor Programming*: the chapters on
  concurrent stacks (the Treiber stack and ABA) and on progress conditions.
- Hans-J. Boehm, "Can Seqlocks Get Along With Programming Language Memory Models?" (MSPC 2012).
