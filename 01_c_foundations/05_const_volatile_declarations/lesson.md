# `const`, `volatile` and reading declarations

## 1. Why it matters

`const` decides what can live in flash instead of scarce RAM and documents which functions
only read their arguments. `volatile` is the one keyword that makes memory-mapped hardware
work: without it, the optimiser removes register polls and merges register writes. Misplacing
either one produces code that passes on the bench at `-O0` and breaks at `-O2` in the field.

## 2. Mental model

**`const` is a compile-time access rule.** It says "you may not write through this name". It
doesn't change how the CPU accesses memory. If the *object itself* is defined `const` (for
example `static const uint8_t table[]`), the toolchain may place it in `.rodata`, which is
flash on an MCU and a read-only page on Linux. Writing to it is then undefined behaviour,
usually a fault.

**`volatile` is an optimisation rule.** Each access to a volatile object is an observable side
effect. The compiler must perform every read and write you wrote, exactly as often as written,
and keep volatile accesses in program order relative to each other.

```
             C source                           what -O2 may emit
 non-volatile:                              non-volatile:
   while ((SR & TXE) == 0) {}                 r0 = load SR          <- loaded ONCE
                                              loop: test r0; beq loop   (spins forever)
 volatile:                                  volatile:
   while ((SR & TXE) == 0) {}                 loop: r0 = load SR    <- loaded every time
                                                    test r0; beq loop
 two writes, non-volatile:                  only the last store survives:
   CR = 1; CR = 2;                            store CR, 2
 two writes, volatile:                      both stores, in order:
   CR = 1; CR = 2;                            store CR, 1 ; store CR, 2
```

What `volatile` does **not** do:
- It doesn't make `x++` atomic. That is still load, add, store, and an interrupt can land
  between them.
- It doesn't order non-volatile accesses around it, and it doesn't emit CPU memory barriers.
  It is not a synchronisation primitive between threads or cores. See
  `04_concurrency_and_rtos/02_volatile_is_not_atomic`.

**Reading declarations.** Start at the name, go right through `[]` and `()`, then left through
`*` and qualifiers, and step outward one level of parentheses at a time. A qualifier applies to
the thing on its left (or to its right if it's leftmost).

```
const volatile uint32_t *const REG = (const volatile uint32_t *)0x40011000u;
                               ^
 REG is a const pointer ------/   (the pointer can't be re-seated)
      to a volatile uint32_t      (every read really happens)
      that is const               (this code may not write it: read-only status register)
```

## 3. Core concepts

### 3.1 Where `const` goes
From [examples/const_pointer_variants.c](examples/const_pointer_variants.c):

| Declaration | `p = &y` | `*p = 5` | Typical use |
|---|---|---|---|
| `uint32_t *p` | yes | yes | output buffer |
| `const uint32_t *p` (= `uint32_t const *p`) | yes | no | input buffer parameter |
| `uint32_t *const p` | no | yes | fixed pointer to a peripheral's data |
| `const uint32_t *const p` | no | no | fixed pointer to a ROM table |

Adding `const` is always implicit (a `uint8_t *` converts to `const uint8_t *`). Removing it
needs a cast, and the cast is a red flag in review.

### 3.2 `const` objects and flash
```c
static const uint16_t kSineTable[256] = { ... };   /* .rodata -> flash, 0 bytes of RAM */
static uint16_t sine_table[256] = { ... };         /* .data   -> flash copy AND RAM copy */
const char *const kNames[] = {"idle", "run"};     /* both consts needed for the array to be in flash */
```
Section placement is the topic of `03_memory_deep_dive/01_storage_layout`.

### 3.3 Register blocks with `volatile`
From [examples/volatile_register.c](examples/volatile_register.c):

```c
typedef struct {
    volatile uint32_t SR;   /* 0x00 */
    volatile uint32_t DR;   /* 0x04 */
    volatile uint32_t BRR;  /* 0x08 */
    volatile uint32_t CR1;  /* 0x0C */
} uart_regs_t;
_Static_assert(offsetof(uart_regs_t, CR1) == 0x0C, "CR1 offset");
#define UART1 ((uart_regs_t *)0x40011000u)
```

Vendor headers (CMSIS) use exactly this pattern. `__IO` is `volatile`, and `__I` is
`volatile const` for read-only registers.

### 3.4 Read-modify-write and special register types
- `REG |= BIT` is a read, a modify and a write. On **write-only** registers the read returns
  junk, so keep a RAM shadow copy (exercise 03).
- On **write-1-to-clear** status registers, `ICR = ICR | flag` or `ICR = ISR` clears flags you
  never handled. Write exactly the bits you serviced (exercise 04).
- Some peripherals clear flags on *read*. An extra read in a debug `printf` or a debugger
  watch window can make events vanish.
- Many MCUs provide set/clear registers (`BSRR` on STM32) so a single write changes one pin
  without any read-modify-write. That is also atomic with respect to interrupts.

### 3.5 Legitimate uses of `volatile`
1. Memory-mapped peripheral registers.
2. Variables shared with a signal handler (`volatile sig_atomic_t`) or modified by an ISR and
   polled by the main loop on a single core, *when the access itself is a single
   naturally-aligned load/store*. Anything read-modify-write still needs a critical section or
   an atomic.
3. Locals that must survive `longjmp`.
4. Delay loops or benchmarks where you must stop the optimiser deleting work (prefer
   intrinsics or barriers for this where available).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| Missing `volatile` on a polled flag or register | loop hoisted, hangs at `-O2` but works at `-O0` |
| `volatile` used for inter-thread sync | data race (UB). TSan reports `data race` |
| Casting away `const` and writing to a const object | UB. Segfault on Linux (`.rodata`), fault or silent no-op on flash |
| `volatile` struct copied with `memcpy` | `memcpy` takes a non-volatile pointer, so the volatile accesses become plain ones. Copy member by member |
| `const` on a pointer that should be `const` on the data (or the other way round) | API lies. The compiler can't help callers |
| `x = REG; if (x & A) ... if (REG & B)` | two separate reads see two different hardware states |
| Bit-fields over registers | access width and bit order are implementation-defined, so the compiler may use byte accesses the peripheral rejects |

## 5. MISRA / CERT lens

- **MISRA C:2012, pointer conversions (Rules 11.x).** A cast must not remove `const` or
  `volatile` from the type pointed to. Casts between integers and pointers are restricted
  (they're allowed for register addresses with a documented deviation).
- MISRA C asks that a pointer parameter point to a `const`-qualified type whenever the
  function doesn't modify the pointee (an advisory rule). This is const-correctness made
  mandatory practice.
- MISRA C restricts side effects in expressions involving volatile objects, because each
  volatile access *is* a side effect. `a = REG + REG;` reads the register twice in an
  unspecified order.
- **CERT C, EXP rules.** Don't cast away a `const` qualification. Don't access a volatile
  object through a non-volatile reference.

## 6. Interview questions

1. **[CORE]** Explain `const int *p`, `int *const p` and `const int *const p`.
   <details><summary>Answer</summary>

   Pointer to const int (data read-only through p, p can move). Const pointer to int (p fixed,
   data writable). Const pointer to const int (both fixed). Read right to left from the name.
   </details>
2. **[CORE]** What does `volatile` guarantee, and what doesn't it?
   <details><summary>Answer</summary>

   Every access in the source is performed, with the same count and in order relative to other
   volatile accesses. The compiler can't cache the value in a register or delete or merge the
   accesses. It doesn't guarantee atomicity, ordering of non-volatile accesses, or any CPU
   memory barrier, so it isn't a thread synchronisation tool.
   </details>
3. **[CORE]** Can a variable be both `const` and `volatile`? Give an example.
   <details><summary>Answer</summary>

   Yes. A read-only hardware status register: software may not write it (`const`), but
   hardware changes it, so every read must happen (`volatile`). For example
   `const volatile uint32_t *const STATUS = ...;`.
   </details>
4. **[CORE]** Can a pointer itself be volatile? When would you want that?
   <details><summary>Answer</summary>

   `uint8_t *volatile p` makes the pointer variable volatile. You'd want it when an ISR updates
   the pointer (for example a DMA buffer pointer swapped in an interrupt) while the main loop
   reads it. The data it points to isn't volatile unless also qualified.
   </details>
5. Why does a polling loop work at `-O0` but hang at `-O2`?
   <details><summary>Answer</summary>

   The flag isn't `volatile`. At `-O2` the compiler proves nothing in the loop writes it,
   loads it once, and turns the loop into an infinite one. At `-O0` it reloads every
   iteration by accident.
   </details>
6. What goes wrong with `ICR |= RX_FLAG` or `ICR = ISR` on a write-1-to-clear register?
   <details><summary>Answer</summary>

   You write ones for flags you didn't service, which clears them, so those interrupts are
   lost. Write only the flags you handled: `ICR = RX_FLAG`.
   </details>
7. **[CORE]** `const char *const names[] = {"a", "b"};` Why both consts?
   <details><summary>Answer</summary>

   The first `const` makes the characters read-only. The second makes the array of pointers
   itself const, so the whole table can live in flash. Without the second, the pointer array
   is modifiable and must be in RAM (`.data`), with an initialiser copy in flash.
   </details>
8. Is `memcpy(&local, &periph->regs, sizeof local)` OK for a block of volatile registers?
   <details><summary>Answer</summary>

   No. `memcpy` discards the volatile qualification. It may use any access width, order or
   count, which can trigger read side effects or bus faults on registers that only accept
   32-bit accesses. Read each register explicitly.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [What does this const lock?](exercises/01_warmup_const_placement_quiz/exercise.c) |
| 02 | core | implement | [Poll a status register with a timeout](exercises/02_core_poll_with_timeout/exercise.c) |
| 03 | core | implement | [Write-only register through a shadow copy](exercises/03_core_write_only_shadow/exercise.c) |
| 04 | core | find the bug | [The interrupt acknowledge that loses events](exercises/04_core_find_bug_irq_ack/exercise.c) |
| 05 | core | find the bug | [Casting away const](exercises/05_core_find_bug_const_cast/exercise.c) |
| 06 | interview | implement | [Polled UART driver from a register map](exercises/06_interview_uart_register_driver/exercise.c) |
| 07 | interview | quiz | [Read these declarations](exercises/07_interview_declaration_quiz/exercise.c) |

## 8. Further reading

- Peter van der Linden, *Expert C Programming: Deep C Secrets*, Chapter 3 "Unscrambling
  Declarations in C".
- Kernighan & Ritchie, *The C Programming Language*, 2nd ed., Section 5.12 "Complicated
  Declarations".
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the material on type qualifiers.
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed.: the
  chapters on the memory system and CMSIS peripheral access.
- SEI CERT C Coding Standard: EXP rules on qualifiers (free online).
