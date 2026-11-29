# Hardware memory barriers: DMB, DSB, ISB

## 1. Why it matters

Program order isn't the order in which memory sees your accesses. Compilers reorder, cores buffer
writes and fetch instructions ahead, and on multicore and cached systems other observers (a DMA
engine, another core, a peripheral) can see writes in a different order or later than you expect.
Barriers are how you say "this must be done before that", and the bugs from missing ones are the
worst kind: rare, timing-dependent, and absent in the debugger.

## 2. Mental model

```
 program order:  STR desc.len ; STR desc.ctrl ; STR DOORBELL        (DMA must see desc first)

   core ──► write buffer ──► bus/interconnect ──► RAM / peripheral
            (stores may drain later, merge, or reach different
             destinations in a different order)

 compiler barrier    "" ::: "memory"   constrains the compiler only          emits nothing
 DMB  data memory barrier    accesses before are observed before accesses after
 DSB  data sync barrier      no later instruction executes until earlier accesses COMPLETE
 ISB  instruction sync       flush the pipeline: later instructions are fetched again
                             (new MPU, FPU, CONTROL, VTOR state, freshly written code)

 strength: compiler < DMB < DSB;  ISB is about instructions, usually paired after a DSB
```

## 3. Core concepts

### 3.1 Compiler barriers versus hardware barriers
On a single-core MCU, an ISR and the main loop see the same core's view of memory, so the only
reordering that matters is the compiler's: `volatile`, a compiler barrier, or the "memory" clobber
in CMSIS `__disable_irq()` is enough. As soon as another observer is involved (DMA, another core,
a peripheral that must see writes in order or complete), the CPU's ordering matters too, and that
takes a real barrier instruction ([examples/fences_message_passing.c](examples/fences_message_passing.c)).

### 3.2 Memory types decide what can be reordered
Peripherals live in **Device** (or Strongly-ordered) memory: no caching, no speculation, accesses
kept in order with respect to each other. RAM and flash are **Normal** memory: cacheable, and
accesses may be reordered or merged. The MPU's TEX/C/B bits set the type per region (exercise 02).
Most barrier requirements arise at the boundary: Normal-memory data that a Device-memory write
(a doorbell) announces.

### 3.3 The sequences firmware needs
- **DMB** between filling a DMA descriptor or shared buffer in RAM and the write that tells
  another observer to use it.
- **DSB** after clearing a peripheral interrupt flag at the end of a handler (or read the register
  back), so the write completes before the exception returns (exercise 05); and before `WFI`.
- **DSB + ISB** after enabling the MPU, enabling the FPU through CPACR, relocating code into RAM
  before running it, and enabling caches. **ISB** after `MSR CONTROL`.

The code for all of these is in [arm/barrier_sequences.c](arm/barrier_sequences.c), built by the
`arm-cross` preset, and exercise 03 writes them against a mock that checks the order. Arm's
application note AN321 points out that the simple pipelines of the Cortex-M3 and M4 don't need some
of these in practice; they're still architecturally required, and needed on the Cortex-M7 and
multicore parts, so write them.

### 3.4 C11 atomics compile to barriers
Release/acquire atomics and fences make the compiler emit what the target needs
(exercise 06):

| | Cortex-M4 (GCC 10) | AArch64 (Clang 14) | x86-64 |
|---|---|---|---|
| acquire load | `ldr; dmb ish` | `ldar` | `mov` |
| release store | `dmb ish; str` | `stlr` | `mov` |
| seq_cst store | `dmb ish; str; dmb ish` | `stlr` | `xchg` |
| seq_cst fence | `dmb ish` | `dmb ish` | `mfence` or `lock or` |

So for data shared between cores, prefer C11 atomics to hand-written barriers. Use explicit
DMB/DSB/ISB for what C11 can't express: device writes completing, context changes, and new code.

### 3.5 Exclusive access
Armv7 builds atomic read-modify-write from `LDREX`/`STREX`: the store succeeds only if the
exclusive monitor still holds the reservation, which any intervening store to the address or any
exception entry or return clears. A lock adds a DMB after acquiring and before releasing
(exercise 04). `atomic_compare_exchange_weak` compiles to the same loop. Armv6-M (Cortex-M0/M0+)
has no exclusives: disable interrupts instead.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| no DSB after clearing an interrupt flag at the end of an ISR | spurious re-entry: double counts (exercise 05) |
| no DMB between a DMA descriptor and its doorbell | the engine reads a half-written descriptor |
| enabling the MPU or FPU without DSB + ISB | the next instructions run with the old state |
| `volatile` used as a substitute for barriers between cores | the CPU still reorders |
| hand-written barriers where C11 atomics would do | fragile, often wrong for another target |
| `STREX` of 1 onto a lock that `LDREX` read as taken | two owners at once |
| treating a failed `STREX` as "lock is held" | needless failures in `trylock` |
| no DSB before `WFI` | the core sleeps with writes still in flight |
| testing barrier code only in the debugger | single-stepping drains every buffer and hides the bug |

## 5. MISRA / CERT lens

- MISRA C requires that assembly be encapsulated and isolated: keep barriers in small inline
  functions or macros (CMSIS's `__DMB()` and friends) instead of scattering `asm` statements.
- C11 atomics are permitted under MISRA C:2012 Amendment 4 with restrictions; their memory orders
  should be documented and justified.
- **CERT C:** CON43-C (do not allow data races), CON40-C (do not refer to an atomic variable
  twice in an expression), and the general requirement that shared data be protected by atomics or
  synchronisation, not by `volatile`.

## 6. Interview questions

1. **[CORE]** What's the difference between DMB, DSB and ISB?
   <details><summary>Answer</summary>

   DMB orders memory accesses: those before it are observed before those after. DSB also waits for
   earlier accesses to complete before executing any later instruction. ISB flushes the pipeline
   so later instructions are fetched again under the current context (after changes to MPU,
   CONTROL, FPU enable, VTOR, or newly written code).
   </details>
2. **[CORE]** When does a single-core Cortex-M program need a hardware barrier?
   <details><summary>Answer</summary>

   When something other than the core observes memory: a DMA engine (DMB before the doorbell), a
   peripheral whose write must complete (DSB after an interrupt flag clear, before WFI), or the
   core's own instruction stream and configuration (DSB + ISB after MPU or FPU enable, new code,
   ISB after CONTROL). Between an ISR and main code alone, a compiler barrier or `volatile`
   suffices.
   </details>
3. Why can an interrupt handler run twice for one event?
   <details><summary>Answer</summary>

   The write that clears the peripheral's flag can still be in the write buffer when the handler
   returns. The interrupt line is still asserted, so the NVIC takes it again. Fix it with a DSB
   after the clear, or by reading the register back.
   </details>
4. How do C11 atomics relate to hardware barriers?
   <details><summary>Answer</summary>

   The memory order tells the compiler which barriers or special instructions to emit for the
   target: on Armv7, `dmb ish` around loads and stores; on AArch64, `ldar`/`stlr`; on x86-64,
   mostly nothing, because the hardware is already strongly ordered, except `xchg` or `mfence` for
   sequential consistency.
   </details>
5. How do LDREX and STREX implement an atomic increment?
   <details><summary>Answer</summary>

   Loop: `LDREX` the value (setting the monitor), add one, `STREX` the result; if `STREX` returns
   1 (the reservation was lost to another access or an exception), repeat. Add DMBs if the
   increment must order other accesses (as a lock does).
   </details>
6. What is Device memory, and why aren't peripheral registers cached?
   <details><summary>Answer</summary>

   A memory type for side-effecting locations: accesses can't be cached, merged, repeated or
   speculated, and stay in order relative to each other. A cached status register would return
   stale values, and a merged or repeated write could trigger hardware actions twice or not at all.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which barrier?](exercises/01_warmup_which_barrier_quiz/README.md) |
| 02 | warm-up | implement | [Memory types: the MPU attribute bits](exercises/02_warmup_mpu_memory_types/README.md) |
| 03 | core | implement | [Write the barrier sequences](exercises/03_core_barrier_sequences/README.md) |
| 04 | core | implement | [A spinlock from LDREX/STREX, with its barriers](exercises/04_core_exclusive_spinlock/README.md) |
| 05 | core | find the bug | [The 1 kHz tick that counts 2 kHz](exercises/05_core_find_bug_isr_reentry/README.md) |
| 06 | interview | quiz | [What does the compiler emit for C11 atomics?](exercises/06_interview_what_the_compiler_emits/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _03_memory_barriers --output-on-failure

# see the barriers for yourself
echo '#include <stdatomic.h>
atomic_int x; int f(void){return atomic_load_explicit(&x, memory_order_acquire);}' > /tmp/a.c
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -O2 -S -o - /tmp/a.c | grep -E 'ldr|dmb'
```

## 8. Further reading

- Arm, application note *AN321: ARM Cortex-M Programming Guide to Memory Barrier Instructions*
  (free): which barriers each situation needs, architecturally and on each Cortex-M core.
- Arm, *ARMv7-M Architecture Reference Manual* (free): memory types, the ordering model, barrier
  instructions and the exclusive monitor.
- Paul E. McKenney, *Memory Barriers: a Hardware View for Software Hackers* (free): why store
  buffers and invalidation queues make barriers necessary.
- Linux kernel documentation, *memory-barriers.txt* (free): barrier semantics and the device I/O
  ordering rules drivers rely on.
- Peter Sewell et al., *C/C++11 mappings to processors* (free, University of Cambridge): the
  instruction sequences each memory order compiles to on Arm, x86, POWER and others.
