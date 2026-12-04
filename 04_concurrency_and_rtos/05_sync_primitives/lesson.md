# Semaphores, barriers, read-write locks and spinlocks

## 1. Why it matters

A mutex and a condition variable can express everything, but real systems lean on a few
higher-level shapes again and again: "N of these resources", "this event happened", "everyone
finished this frame", "many readers, rare writers", "two cores, a few instructions". Each has a
primitive built for it, with its own failure mode: a semaphore used as a mutex loses priority
inheritance, a barrier without a generation count deadlocks on its second use, a read-write lock
can starve writers, and a spinlock on a single core burns its whole time slice.

## 2. Mental model

```
 primitive          state                     waits until                     owner?
 ─────────────────  ────────────────────────  ──────────────────────────────  ──────
 mutex              locked / unlocked         unlocked                        yes
 counting sem       count of permits          count > 0, then count--         no
 binary sem         0 / 1                     1, then 0                       no
 latch              countdown, one shot       count reaches 0                 no
 barrier            arrivals + generation     all N arrived in MY phase       no
 rwlock             readers n / writer 1      no writer (read) / nobody (write)  yes
 spinlock           flag or tickets           flag clear (busy-waiting)       yes

 barrier, phase by phase:

   worker0 ──work──┐                 ┌──work──┐
   worker1 ──work──┼─ all arrived ──►┼──work──┼─► ...
   worker2 ──work──┘   completion    └──work──┘
                       runs once,
                       generation++
```

"Owner?" is the column that matters most on an RTOS: only a primitive with an owner can apply
priority inheritance, because the kernel must know whose priority to raise.

## 3. Core concepts

### 3.1 Semaphores: counting and signalling
A semaphore is a counter with an atomic wait-and-decrement ([examples/semaphores.c](examples/semaphores.c)).
Initialised to N, it limits concurrency to N (DMA channels, buffer slots). Initialised to 0, it's
a **signal**: an ISR or another thread posts, a task waits, and a post with nobody waiting is
remembered. Standard C has no semaphore type, so the example builds one from a mutex, a
condition variable and a count, and so does exercise 01. C++20 has `std::counting_semaphore`.
Because any thread may post, a semaphore has no owner, so don't use a binary semaphore as a
mutex on an RTOS: you lose priority inheritance and recursive-lock detection
([07 FreeRTOS sync](../07_freertos_sync_and_ipc/lesson.md)).

### 3.2 Condition variables have no memory
A semaphore remembers a post; a condition variable doesn't remember a signal. Every condition
variable needs a predicate (shared state under the mutex) checked in a loop: otherwise a signal
sent before the wait is lost, and a spurious wakeup looks like an event (exercise 05).

### 3.3 Latches and barriers
A **latch** counts down once: "start when all N workers are initialised". A **barrier** is
reusable: N threads meet at the end of every phase. A barrier built by hand needs a
**generation** number, because by the time a sleeping thread wakes, the arrival count may already
belong to the next phase (exercise 03). C++20 provides `std::latch` and `std::barrier`; the
barrier's completion function runs once per phase, before anyone is released, which is the
natural place to combine per-thread results ([examples/cpp20_sync.cpp](examples/cpp20_sync.cpp),
exercise 07). Standard C has no barrier, so exercise 03 builds one from a mutex and a
condition variable.

### 3.4 Read-write locks
Many readers at once, or one writer ([examples/rwlock_config.c](examples/rwlock_config.c)). They
pay off when reads are long and frequent and writes rare (a configuration table, a map); for short
sections the extra bookkeeping makes them slower than a mutex. The policy matters: reader
preference can starve writers forever under steady read load, writer preference can starve
readers (exercise 04). Standard C has no read-write lock, so the example builds one from a
mutex and a condition variable. C++ has `std::shared_mutex`, which leaves the policy to the
implementation.

### 3.5 Spinlocks
A spinlock busy-waits instead of sleeping. That's only sensible when the holder is running on
**another core** at the same moment and the section is a few instructions, so spinning is
cheaper than two context switches. On a single core the holder can't run while you spin: with
round-robin scheduling the spinner wastes its whole slice, and with strict priorities a
higher-priority spinner never lets the holder run at all, a deadlock
([examples/single_core_spin_model.c](examples/single_core_spin_model.c)). On one core, mask
interrupts for short sections and block for long ones. A test-and-set spinlock is unfair; a
**ticket lock** serves cores in arrival order (exercise 06). Kernels disable preemption (and often
interrupts) while holding a spinlock, so the holder is never descheduled.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| binary semaphore used as a mutex on an RTOS | no priority inheritance: unbounded priority inversion |
| condition variable without a predicate | lost wakeups (signal before wait) and phantom events (spurious wakeups) |
| `if` instead of `while` around `cnd_wait` | acting on a state that no longer holds |
| barrier that waits for `count == N` instead of a generation change | deadlock on the second phase |
| reader-preferring rwlock under constant read load | writers starve |
| rwlock around a two-instruction section | slower than a mutex |
| spinlock on a single core | the spinner burns its slice, or deadlocks against a lower-priority holder |
| sleeping or blocking while holding a spinlock | every other core spins for the whole sleep |
| locking a mutex or calling `printf` in a signal handler | not async-signal-safe: deadlock or corruption (set a `volatile sig_atomic_t` flag instead) |
| destroying a semaphore, barrier or mutex while a thread still waits on it | undefined behaviour |

## 5. MISRA / CERT lens

- MISRA C has no rules about specific synchronisation primitives; it requires that concurrency
  be analysed and documented, and its C11 amendment restricts the use of `<threads.h>` and
  `<stdatomic.h>` to well-defined patterns. Safety standards add the requirement to bound
  blocking times, which is why owner-aware mutexes with priority inheritance or ceilings are
  preferred over semaphores for mutual exclusion.
- **CERT C:** CON31-C (do not destroy a mutex while it is locked), CON35-C (avoid deadlock by
  locking in a predefined order), CON36-C (wrap functions that can spuriously wake up in a loop),
  CON38-C (preserve thread safety and liveness when using condition variables), CON43-C (do not
  allow data races in multithreaded code).

## 6. Interview questions

1. **[CORE]** What's the difference between a mutex and a binary semaphore?
   <details><summary>Answer</summary>

   A mutex has an owner: only the thread that locked it may unlock it, which lets the system
   detect misuse and apply priority inheritance. A binary semaphore has no owner: any thread or
   ISR can post it, which makes it the right tool for signalling an event and the wrong one for
   mutual exclusion.
   </details>
2. **[CORE]** When would you use a counting semaphore?
   <details><summary>Answer</summary>

   To manage N interchangeable resources (buffers, DMA channels, connection slots): wait takes
   one, post returns one. Also to count events that must each be handled, such as an ISR posting
   once per received packet.
   </details>
3. **[CORE]** Why are spinlocks a bad idea on a single-core system?
   <details><summary>Answer</summary>

   The holder can't make progress while the spinner occupies the only CPU, so spinning wastes the
   rest of the time slice; with strict priority scheduling, a higher-priority spinner prevents the
   lower-priority holder from ever running, a deadlock. Disable interrupts briefly or block
   instead.
   </details>
4. What's the difference between a latch and a barrier?
   <details><summary>Answer</summary>

   A latch counts down once and stays open: a one-time start gate. A barrier resets after every
   phase so the same threads can synchronise repeatedly, and can run a completion step once per
   phase.
   </details>
5. Why does a hand-written barrier need a generation counter?
   <details><summary>Answer</summary>

   The last thread resets the arrival count for the next phase before the others wake up. A
   waiter that checks `count == N` sees the reset value and sleeps forever. Waiting for the
   generation to change asks the right question: has my phase completed?
   </details>
6. When is a read-write lock worse than a mutex?
   <details><summary>Answer</summary>

   When critical sections are short (the rwlock's own bookkeeping dominates), when writes are
   frequent, or when its policy starves one side. Measure before replacing a mutex.
   </details>
7. What makes a ticket lock fair, and what's its weakness?
   <details><summary>Answer</summary>

   Each acquirer takes a sequence number and waits until it's served, so cores enter in arrival
   order. The weakness: if the next ticket holder is preempted, everyone behind it waits even
   though the lock is free; and all waiters spin on the same cache line, which scales badly on
   many cores (queue locks such as MCS spin on a per-waiter line instead).
   </details>
8. Why does a condition variable need a predicate?
   <details><summary>Answer</summary>

   It has no memory: a signal with no waiter is lost, and waits may return spuriously. The
   predicate is the real state, protected by the mutex and re-checked in a loop, so a waiter
   neither misses an event that already happened nor acts on one that didn't.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [A counting semaphore from a mutex and a condition variable](exercises/01_warmup_counting_semaphore/exercise.c) |
| 02 | warm-up | quiz | [Which primitive?](exercises/02_warmup_which_primitive_quiz/exercise.c) |
| 03 | core | implement | [A reusable (cyclic) barrier](exercises/03_core_cyclic_barrier/exercise.c) |
| 04 | core | implement | [Writers first: a read-write lock that doesn't starve writers](exercises/04_core_writer_preferring_rwlock/exercise.c) |
| 05 | core | find the bug | [The completion event that gets lost](exercises/05_core_find_bug_lost_event/exercise.c) |
| 06 | core | implement | [A fair spinlock: the ticket lock](exercises/06_core_ticket_lock/exercise.c) |
| 07 | interview | implement | [Parallel per-frame processing with `std::barrier`](exercises/07_interview_cpp_parallel_frames/exercise.cpp) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Allen B. Downey, *The Little Book of Semaphores* (free, Green Tea Press): semaphore patterns
  (signalling, rendezvous, barriers, readers-writers) as puzzles with solutions.
- Maurice Herlihy and Nir Shavit, *The Art of Multiprocessor Programming* (Morgan Kaufmann; 2nd
  ed. 2020 with Victor Luchangco and Michael Spear): the chapters on spin locks and contention
  (test-and-set, back-off and queue locks) and on monitors and blocking synchronisation.
- Anthony Williams, *C++ Concurrency in Action*, 2nd ed. (Manning, 2019): latches, barriers and
  `std::shared_mutex` in C++.
- cppreference.com, C "Concurrency support library" (free online): `<threads.h>`, including
  `cnd_wait` and `cnd_timedwait` and their spurious wakeups.
- SEI CERT, *C Coding Standard* (free online): the CON rules referenced above.
