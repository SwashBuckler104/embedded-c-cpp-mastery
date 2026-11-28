# Interrupts: vector table, NVIC priorities, ISR rules, critical sections

## 1. Why it matters

Interrupts are how firmware reacts to the world on time: a byte arriving, a timer expiring, a
sensor finishing a conversion. They are also where the hardest embedded bugs live: data shared
between an ISR and the main loop, priority settings that let a slow handler delay a fast one, a
critical section that unmasks interrupts too early, and ISRs that block. An interviewer for any
embedded role will ask about all of these.

## 2. Mental model

```
 thread mode (main loop / RTOS task)            handler mode
 ─────────────────────────────────── IRQ 37 pending, enabled, priority more urgent ──┐
   ...                                                                                 │
   x = shared;      ◄── interrupted between any two instructions                      ▼
   ...              hardware: push r0-r3, r12, lr, pc, xPSR onto the current stack (12 cycles)
                              lr = EXC_RETURN (0xFFFFFFF9 / ...FD)
                              pc = vector_table[16 + 37]            ──► USART1_IRQHandler()
                                                                         read DR, clear flag,
   ◄────────────────────────────── bx lr with EXC_RETURN: hardware pops ◄─ push to ring buffer
   continues exactly where it stopped
```

- **The vector table** is an array of handler addresses (entry 0 is the initial stack pointer).
  Exception number = CMSIS IRQn + 16.
- **The NVIC** holds an enable, pending and active bit and a priority for every interrupt, and
  decides what runs. Lower priority numbers are more urgent, and only a *strictly* more urgent group
  priority preempts.
- **Hardware stacking** saves the caller-saved registers, so an ordinary AAPCS C function is a
  valid handler. Here is the SysTick handler from [arm/irq_demo.c](arm/irq_demo.c), as built:

```
08000040 <SysTick_Handler>:
 8000040: ldr  r2, [pc, #8]    ; &g_ticks (0x20000000)
 8000042: ldr  r3, [r2, #0]
 8000044: adds r3, #1
 8000046: str  r3, [r2, #0]
 8000048: bx   lr              ; lr holds EXC_RETURN: this is an exception return
```

## 3. Core concepts

### 3.1 The vector table
[examples/vector_table.c](examples/vector_table.c) shows the layout and the dispatch, and
[arm/irq_demo.c](arm/irq_demo.c) builds a real Cortex-M4 image (with the startup file of
[03 Memory: storage layout](../../03_memory_deep_dive/01_storage_layout/lesson.md), whose weak
aliases let an application override any handler by defining it). Unused vectors go to a default
handler that parks the CPU where a debugger can see it. Bootloaders and run-time handler
installation relocate the table to RAM through `SCB->VTOR`, which has an alignment rule (exercise
03).

### 3.2 Priorities, preemption and nesting
Each interrupt has a priority byte with only the top `__NVIC_PRIO_BITS` implemented (4 on STM32).
`PRIGROUP` splits it into a **group** (preemption) part and a **sub**priority part (exercise 02).

- A pending interrupt preempts only if its group priority is strictly more urgent than the
  current execution priority. Equal groups never nest.
- Among pending interrupts, the lowest group priority runs first, then the lowest subpriority, then
  the lowest exception number (exercise 06).
- **Tail-chaining:** when an ISR ends and another is pending, the core jumps straight to it without
  popping and pushing the registers. **Late arrival:** a more urgent interrupt arriving during
  stacking is serviced first, using the same stack frame.

Design rule: priority follows *deadline*, not importance. Short, time-critical handlers (motor
commutation, encoder capture) get the most urgent priorities. Communication and bookkeeping get
less urgent ones.

### 3.3 ISR rules
1. **Short and bounded.** Acknowledge the hardware, move the data (into a ring buffer, a FIFO or a
   DMA descriptor), set a flag or notify a task, return. Defer everything else.
2. **Never block:** no mutexes, delays, blocking queue calls, `printf` or `malloc`.
3. **Clear the source** (the peripheral flag), not just the NVIC pending bit. A level-sensitive
   source re-triggers otherwise.
4. Under FreeRTOS, call only `...FromISR` APIs, and only from ISRs at or below
   `configMAX_SYSCALL_INTERRUPT_PRIORITY` (see
   [04 Concurrency: FreeRTOS sync and IPC](../../04_concurrency_and_rtos/07_freertos_sync_and_ipc/lesson.md)).

### 3.4 Sharing data with an ISR
- A single, aligned, word-sized variable written by one side and read by the other only needs to be
  `volatile` (single core), plus attention to ordering if it publishes other data.
- Anything bigger, or any read-modify-write by both sides, needs a **critical section** in the
  thread-mode code (the ISR can't be interrupted by the main loop), or a lock-free structure such as
  an SPSC ring buffer. Details and the classic lost-update bug are in
  [04 Concurrency: volatile is not atomic](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/lesson.md)
  and [lock-free queues](../../04_concurrency_and_rtos/04_lock_free_queues/lesson.md).

### 3.5 Critical sections: PRIMASK and BASEPRI
```c
static inline uint32_t irq_save(void) {          /* nesting-safe */
    uint32_t primask;
    __asm__ volatile("mrs %0, primask" : "=r"(primask));
    __asm__ volatile("cpsid i" ::: "memory");
    return primask;
}
static inline void irq_restore(uint32_t primask) {
    __asm__ volatile("msr primask, %0" :: "r"(primask) : "memory");
}
```

Always **save and restore**, never end with a bare `__enable_irq()`: a function called from inside
another critical section would unmask interrupts on its caller's behalf (exercise 04). `PRIMASK`
masks every configurable interrupt. `BASEPRI` masks only priorities at or below a threshold, so the
most urgent handlers keep running, and writing it through `BASEPRI_MAX` can only tighten the mask,
which makes nesting automatic (exercise 05). FreeRTOS's critical sections on Cortex-M3/M4 are
exactly this. The `"memory"` clobber also stops the compiler moving accesses out of the section.

### 3.6 Latency
Interrupt latency = the longest time interrupts are masked (critical sections, more urgent ISRs
running) + the 12-cycle entry + the handler's own prologue. Keep critical sections to a few
instructions, and know the worst case. Measure by toggling a GPIO at handler entry and watching
it on a scope or logic analyser against the triggering signal.

### 3.7 Testing interrupt logic on a host
POSIX signals behave like interrupts: asynchronous, preempting, with `sigprocmask` as PRIMASK
([examples/signal_as_interrupt.c](examples/signal_as_interrupt.c)). The priority and masking
*rules* are pure logic and are tested directly (exercises 02, 05 and 06). The register-access layer
of [03 Memory-mapped I/O](../03_memory_mapped_io/lesson.md) covers the handler bodies.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| `__disable_irq(); ... __enable_irq();` in a function called from a critical section | interrupts re-enabled early (exercise 04) |
| shared multi-byte data or read-modify-write without a critical section | torn reads, lost updates |
| non-`volatile` flag set in an ISR | main loop never sees it at `-O2` |
| writing priority 5 straight into an `IPR` byte on a 4-bit device | priority 0 (most urgent) instead of 5 |
| FreeRTOS API from an ISR more urgent than `configMAX_SYSCALL_INTERRUPT_PRIORITY` | random kernel corruption |
| clearing only the NVIC pending bit of a level-triggered source | endless re-entry |
| clearing the flag as the last instruction of the ISR | spurious re-entry (buffered write): add `__DSB()` |
| long or blocking ISR | missed interrupts, jitter in everything less urgent |
| misaligned VTOR | the core fetches handlers from the wrong place |
| stack overflow in an ISR (all ISRs share the MSP) | corrupts whatever is below the main stack |

## 5. MISRA / CERT lens

- **MISRA C:2012** requires that functions are not called recursively (Rule 17.2), which keeps stack
  depth analysable including interrupt nesting, and asks for `volatile` on objects that can change
  asynchronously. Assembly such as `cpsid i` must be encapsulated in dedicated functions or macros
  (Directive 4.3).
- Safety-oriented coding standards add design rules: a documented interrupt priority scheme, a
  bounded maximum masking time, and worst-case stack usage including the deepest possible nesting.
- **CERT C:** call only asynchronous-safe functions within signal handlers (SIG30-C), and don't access
  shared objects in signal handlers unless they are `volatile sig_atomic_t` or lock-free atomics
  (SIG31-C). These are the host-side version of the ISR rules above.

## 6. Interview questions

1. What happens on a Cortex-M between an interrupt being raised and the first line of the ISR?
   <details><summary>Answer</summary>

   If it's enabled and more urgent than the current execution priority, the core stacks r0-r3,
   r12, lr, pc and xPSR onto the current stack, loads `lr` with an EXC_RETURN value, fetches the
   handler address from the vector table, and branches to it, in about 12 cycles with zero-wait
   memory. The hardware saves what AAPCS lets a function clobber, so the ISR is a plain C function.
   </details>
2. How do interrupt priorities, preemption and subpriority work on the NVIC?
   <details><summary>Answer</summary>

   Lower numbers are more urgent. PRIGROUP splits the priority into group and subpriority. Only a
   strictly more urgent group priority preempts a running handler. The subpriority only orders
   pending interrupts of the same group, then the lowest exception number wins.
   </details>
3. What should and shouldn't an ISR do?
   <details><summary>Answer</summary>

   Do: acknowledge and clear the source, move data to a buffer, set a flag or notify a task, and
   return quickly. Don't: block (mutexes, delays, blocking queues), call non-reentrant or unbounded
   functions (`printf`, `malloc`), do long computations, or call non-`FromISR` RTOS APIs.
   </details>
4. How do you protect data shared between an ISR and the main loop?
   <details><summary>Answer</summary>

   For a single aligned word written by one side, `volatile` is enough on a single core. Otherwise
   use a short critical section around the main loop's access (PRIMASK save/restore, or BASEPRI to
   spare urgent ISRs), a lock-free single-producer/single-consumer ring, or C11 atomics where the
   core supports them (LDREX/STREX on M3+).
   </details>
5. PRIMASK vs BASEPRI?
   <details><summary>Answer</summary>

   PRIMASK masks all configurable interrupts. BASEPRI masks only priorities numerically at or
   above its value (0 disables it), so urgent ISRs still run, which is how FreeRTOS keeps
   time-critical handlers alive during kernel critical sections. Writes through BASEPRI_MAX can only
   raise the masking.
   </details>
6. What's wrong with `__disable_irq(); work(); __enable_irq();`?
   <details><summary>Answer</summary>

   It isn't nesting-safe. If the caller already had interrupts masked, this re-enables them on exit.
   Save PRIMASK first and restore it at the end.
   </details>
7. What are tail-chaining and late arrival?
   <details><summary>Answer</summary>

   Tail-chaining: when one ISR ends and another is pending, the core switches directly to the
   next handler without unstacking and re-stacking (about 6 cycles instead of 24). Late arrival: if
   a more urgent interrupt arrives during the stacking for a less urgent one, the core runs the more
   urgent handler first, reusing the frame being stacked.
   </details>
8. How do you measure interrupt latency?
   <details><summary>Answer</summary>

   Drive a GPIO high at the start of the ISR and compare it, on a scope or logic analyser, with the
   external event (or a timer output that triggers it). Use the DWT cycle counter for software-side
   measurements, and look at the worst case over a long run, not the average.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [What may an interrupt handler do?](exercises/01_warmup_isr_rules_quiz/README.md) |
| 02 | warm-up | implement | [Encode NVIC priorities](exercises/02_warmup_nvic_priority_encoding/README.md) |
| 03 | core | implement | [Relocate the vector table to RAM](exercises/03_core_vector_table_relocation/README.md) |
| 04 | core | find the bug | [The critical section that ends too early](exercises/04_core_find_bug_nested_critical_section/README.md) |
| 05 | core | implement | [Mask by priority with BASEPRI](exercises/05_core_basepri_masking/README.md) |
| 06 | interview | implement | [Simulate NVIC preemption](exercises/06_interview_nvic_preemption_simulator/README.md) |
| 07 | interview | quiz | [The Cortex-M exception model](exercises/07_interview_exception_model_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _02_interrupts --output-on-failure
cmake --preset arm-cross && cmake --build --preset arm-cross    # builds arm/irq_demo.c
```

## 8. Further reading

- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. (Newnes,
  2014): the chapters on exceptions and interrupts, exception handling in detail (stacking,
  tail-chaining, late arrival), and interrupt latency.
- Arm, *ARMv7-M Architecture Reference Manual* (free): the exception model, priority grouping and
  BASEPRI_MAX semantics.
- Arm, *CMSIS-Core* documentation (free): `NVIC_EncodePriority`, `NVIC_SetPriority` and the
  `__get_PRIMASK`/`__set_BASEPRI` intrinsics.
- Richard Barry and the FreeRTOS team, *Mastering the FreeRTOS Real Time Kernel* (free): Chapter 7,
  "Interrupt Management", including interrupt nesting and `configMAX_SYSCALL_INTERRUPT_PRIORITY`.
- Jack Ganssle, *The Art of Designing Embedded Systems*, 2nd ed. (Newnes, 2008): the material on
  interrupt design and latency.
