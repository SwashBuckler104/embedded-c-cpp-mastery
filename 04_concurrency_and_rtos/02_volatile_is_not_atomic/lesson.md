# `volatile` is not atomic, and not a barrier

## 1. Why it matters

The most common concurrency bug in firmware is a variable shared between an ISR and the main
loop, "protected" by `volatile`. It survives code review because `volatile` is needed for such
variables, and it survives bench testing because the window is a few instructions wide. Then
an interrupt lands inside a read-modify-write, and a count is lost, a flag is wiped, or a
64-bit timestamp tears. Being able to explain exactly what `volatile` does and doesn't do is a
standard embedded interview question.

## 2. Mental model

`volatile` is an instruction to the **compiler** about **one object**: perform every access I
wrote, as written. It says nothing to the CPU, nothing about other objects, and nothing about
other threads or cores.

```
 volatile uint32_t count;      count++ on Cortex-M:          an ISR fires between them:
                                 LDR  r1, [count]   ; 5        main: LDR r1 = 5
                                 ADDS r1, #1        ; 6        ISR:  LDR, ADD, STR  -> count = 6
                                 STR  r1, [count]   ; 6        main: ADDS r1 = 6; STR -> count = 6
                               volatile guarantees the LDR      one event lost
                               and STR happen; it can't make
                               the three one
```

| Guarantee | `volatile` | C11 atomic (relaxed) | atomic acquire/release | mutex / critical section |
|---|---|---|---|---|
| every access really happens | yes | yes | yes | yes |
| single access can't tear | only if the hardware access is naturally atomic | **yes** | yes | yes |
| read-modify-write is indivisible | **no** | **yes** | yes | yes |
| orders *other* memory accesses | **no** | no | **yes** | yes |
| defined between threads (not a data race) | **no** | yes | yes | yes |
| hardware barrier on weak-memory multicores | no | no | yes (where needed) | yes |

Two consequences on 32-bit MCUs:
- An aligned 32-bit `volatile` read or write is a single `LDR`/`STR`, so it can't tear. A flag
  or a snapshot of a 32-bit counter written by an ISR is safe to *read*.
- A 64-bit value takes two accesses, and an ISR can update it in between (exercise 04).

## 3. Core concepts

### 3.1 The lost update, measured
[examples/demo_ub_volatile_lost_updates.cpp](examples/demo_ub_volatile_lost_updates.cpp): two
threads, a `volatile` counter, 400,000 increments. A typical run here keeps about 235,000.
ThreadSanitizer reports `data race` every time, even on lucky runs. (The demo is C++ because
ThreadSanitizer does not work with C11 `<threads.h>` on GCC 11 and Clang 14.)

### 3.2 The fixes, in order of preference

| Situation | Fix |
|---|---|
| Counter or flag between threads, or ISR and main on M3+ | C11 `atomic_fetch_add`/`atomic_exchange` ([examples/atomic_fix.c](examples/atomic_fix.c)) |
| Multi-field state shared with an ISR | short critical section: save PRIMASK, mask, access, restore (exercise 05) |
| Shared peripheral register | hardware set/clear registers (BSRR), bit-banding, or a critical section (exercise 06) |
| 64-bit hardware counter | hi-lo-hi re-read loop (exercise 04) |
| Data published with a flag | atomic flag with release/acquire (exercise 03) |

On Cortex-M0/M0+ (ARMv6-M) there are no `LDREX`/`STREX` instructions, so atomic
read-modify-writes compile to library calls that mask interrupts. Check `ATOMIC_INT_LOCK_FREE`,
`atomic_is_lock_free`, or `std::atomic<T>::is_always_lock_free`.

### 3.3 Where `volatile` is right
From [examples/volatile_correct_uses.c](examples/volatile_correct_uses.c):
1. Memory-mapped registers.
2. A `volatile sig_atomic_t` flag written by a signal handler, which is the host analogue of an
   ISR setting a flag that the main loop polls.
3. On a single-core MCU, a naturally atomic variable written by an ISR and *read* by the main
   loop (for example a 32-bit tick count). The main loop's read-modify-writes still need
   protection.

### 3.4 `volatile` doesn't order other accesses
The compiler may move non-volatile loads and stores across a volatile access, and the CPU may
reorder too on weakly ordered cores (multicore ARM, RISC-V). Publishing a buffer with a
`volatile` flag is therefore broken in principle (exercise 03). Release/acquire atomics (next
topic) express the ordering, compile to plain loads and stores on single-core Cortex-M, and add
`DMB` barriers where the hardware needs them.

## 4. Pitfalls and UB

| Code | Problem | Caught by |
|---|---|---|
| `volatile int n; ... n++` in ISR and main | lost updates | TSan (host model), review |
| `volatile` flag publishing a struct | reordering; data race | TSan |
| `volatile uint64_t` timestamp read in main | torn value on 32-bit cores | tests that cross a carry |
| `PORT->ODR \|= bit` in main and in an ISR | read-modify-write race | review; use BSRR |
| `__disable_irq(); ... __enable_irq();` in nested code | re-enables interrupts too early | review; save and restore PRIMASK |
| Assuming atomics are free on Cortex-M0 | library calls, hidden interrupt masking | `is_lock_free` checks |

## 5. MISRA / CERT lens

- **MISRA C:2012** requires that volatile objects not be accessed in ways whose number or order
  of accesses is unspecified, for example two volatile reads in one expression. The intent is
  that every hardware access is deliberate.
- **MISRA C:2023** (concurrency additions) requires shared objects to be accessed through
  atomics or under synchronisation, and doesn't accept `volatile` as synchronisation.
- **CERT C, CON rules.** Don't assume `volatile` provides atomicity or ordering between threads.
  Use atomics or locks.
- **CERT C, SIG rule.** Signal handlers may only touch `volatile sig_atomic_t` objects and
  lock-free atomics.

## 6. Interview questions

1. **[CORE]** Is `volatile` enough to share a counter between an ISR and the main loop?
   <details><summary>Answer</summary>

   No. `volatile` makes each access happen, but `counter++` is still a load, an add and a store,
   and the ISR can run between them, so updates are lost. Use an atomic RMW, or mask interrupts
   around the main loop's access. Reading a single aligned 32-bit value written by the ISR is
   safe on 32-bit cores.
   </details>
2. **[CORE]** What exactly does `volatile` guarantee?
   <details><summary>Answer</summary>

   The compiler performs every read and write of that object, in program order relative to other
   volatile accesses, without caching or eliminating any. Nothing about atomicity, ordering of
   other accesses, CPU reordering, or inter-thread visibility.
   </details>
3. **[CORE]** Then why is `volatile` needed at all for ISR-shared variables?
   <details><summary>Answer</summary>

   Without it, the compiler may hoist a load out of a polling loop (it sees no write in the
   loop) and spin forever, or merge or eliminate stores the ISR depends on. `volatile`, or an
   atomic, prevents that. It's necessary, but not sufficient for read-modify-write.
   </details>
4. **[CORE]** How do you read a 64-bit counter updated by hardware or an ISR on a 32-bit MCU?
   <details><summary>Answer</summary>

   Read HI, then LO, then HI again, and retry if the two HI reads differ. Or disable interrupts
   briefly around the two reads for a software counter, or use a sequence counter (seqlock).
   </details>
5. How do you write a critical section on Cortex-M correctly?
   <details><summary>Answer</summary>

   `uint32_t s = __get_PRIMASK(); __disable_irq(); ...; __set_PRIMASK(s);`. Restore the saved
   state, don't blindly enable, so that nested calls work. Keep it short, because it adds
   interrupt latency. BASEPRI masks only lower-priority interrupts.
   </details>
6. What does `atomic_fetch_add` compile to on Cortex-M4 vs Cortex-M0?
   <details><summary>Answer</summary>

   M4 (ARMv7-M): an `LDREX`/`ADD`/`STREX` retry loop, plus `DMB` for the stronger orderings.
   M0 (ARMv6-M): no exclusives, so a libatomic call that masks interrupts, or the code doesn't
   link without one. It isn't lock-free there.
   </details>
7. Why is `GPIO->ODR |= LED` in main a bug if an ISR also writes `ODR`?
   <details><summary>Answer</summary>

   It's a read-modify-write. An ISR write between the read and the write is overwritten with the
   stale value. Use the atomic set/reset register (BSRR), bit-banding, or a critical section.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Atomic event counter with read-and-clear](exercises/01_warmup_atomic_hit_counter/exercise.c) |
| 02 | warm-up | quiz | [What does volatile guarantee?](exercises/02_warmup_volatile_quiz/exercise.c) |
| 03 | core | find the bug (C++) | [Publishing data with a volatile flag](exercises/03_core_find_bug_ready_flag/exercise.cpp) |
| 04 | core | implement | [Read a 64-bit timer via two 32-bit registers](exercises/04_core_read_64bit_timer/exercise.c) |
| 05 | core | implement | [Share a counter with an ISR: the critical section](exercises/05_core_isr_event_counter_critical_section/exercise.c) |
| 06 | interview | find the bug | [An LED that switches the motor off](exercises/06_interview_find_bug_gpio_rmw_race/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed.: the
  chapters on exceptions and interrupt masking (PRIMASK, BASEPRI) and on bit-banding.
- Anthony Williams, *C++ Concurrency in Action*, 2nd ed., Chapter 5 "The C++ memory model and
  operations on atomic types".
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the material on `volatile` and
  on concurrency.
- Eric Eide and John Regehr, "Volatiles Are Miscompiled, and What to Do about It"
  (EMSOFT 2008).
- SEI CERT C Coding Standard: CON and SIG rules (free online).
