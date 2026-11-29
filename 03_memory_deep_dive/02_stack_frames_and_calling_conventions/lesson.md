# Stack frames and calling conventions: AAPCS, System V, and overflow detection

## 1. Why it matters

Every function call is an agreement, the calling convention, about which registers carry
arguments, who saves what, and how the stack is laid out. You need it to read a disassembly, to
write the few lines of assembly a fault handler or context switch needs, to decode a crash dump,
and to size stacks on a microcontroller, where an overflow corrupts memory silently instead of
crashing cleanly.

## 2. Mental model

```
 AAPCS (32-bit Arm, Cortex-M)                 System V x86-64 (Linux desktop)
  args       r0 r1 r2 r3, then stack           args       rdi rsi rdx rcx r8 r9, then stack
  return     r0 (r0:r1 for 64-bit)             return     rax (rax:rdx)
  scratch    r0-r3, r12                        scratch    rax rcx rdx rsi rdi r8-r11
  preserved  r4-r11 (and sp)                   preserved  rbx rbp r12-r15 (and rsp)
  return to  lr (r14); stack 8-byte aligned    return to  pushed by call; stack 16-byte aligned
                                               red zone   128 bytes below rsp for leaf functions

 one frame (grows down):                        Cortex-M exception entry (hardware, no code):
   higher ┌───────────────────────┐              ┌────────┐ ◄─ SP before (+4 if realigned)
          │ caller's frame         │              │ xPSR   │
          │ stack arguments 5..n   │              │ PC     │  the interrupted instruction
          ├───────────────────────┤ ◄─ entry SP  │ LR     │
          │ saved lr / ret address │              │ r12    │
          │ saved r4-r11 used here │              │ r3..r0 │
          │ locals, spills         │              └────────┘ ◄─ SP in the handler; LR = EXC_RETURN
          │ outgoing args          │              (+ s0-s15, FPSCR when the FPU was in use)
   lower  └───────────────────────┘ ◄─ SP
```

The hardware stacks exactly the registers AAPCS lets a function clobber, which is why a
Cortex-M interrupt handler can be an ordinary C function.

## 3. Core concepts

### 3.1 Frames
A function's prologue saves the preserved registers it uses and the return address, then lowers
SP for its locals. The epilogue undoes it. Each call goes deeper, and the space is reused after
return ([examples/frame_chain.c](examples/frame_chain.c)). The optimiser removes frames where it
can (inlining, tail calls, `-fomit-frame-pointer`), which is why debugging builds keep frame
pointers and why backtraces of optimised code need unwind tables.

### 3.2 Arguments and return values
Arguments that fit go in registers. The rest, and anything whose address is taken, go to the
stack. A struct passed by value is copied, and a large one is copied at every call; pass
`const T *` instead. Small structs return in registers; large ones through a hidden pointer to
caller memory ([examples/varargs_and_passing.c](examples/varargs_and_passing.c)). Keeping
hot-path functions to at most four arguments on Cortex-M avoids stack traffic.

### 3.3 Variadic functions
The callee has no type information: callers apply the default argument promotions, and
`va_arg` must name the promoted type (`int` for `char`/`short`, `double` for `float`). Walking a
list twice needs `va_copy` (exercise 02). Mark your own `printf`-like functions with
`__attribute__((format(printf, n, m)))` so the compiler checks every call (exercise 07).

### 3.4 Exception entry on Cortex-M
On an exception the core pushes r0-r3, r12, LR, PC and xPSR (plus 18 FP words if the FPU was
active), sets LR to an EXC_RETURN value saying which stack and frame type to restore, and jumps
to the handler. A fault handler reads that frame to recover the faulting PC and the caller's LR,
and the Configurable Fault Status Register to learn the cause (exercise 05). On ARMv7-M the
exception frame is 8-byte aligned, with a flag in xPSR bit 9 if the hardware had to insert
4 bytes of padding.

### 3.5 Sizing stacks and catching overflows
Stack use must be bounded **by construction**: no recursion, no unbounded VLAs or `alloca` on
embedded targets (exercise 06). Then measure two ways. Statically, `-fstack-usage` gives each
frame, and a call graph gives the deepest path, plus one exception frame and handler per
interrupt priority level that can nest (exercise 03). Dynamically, paint the stack and check the
high-water mark ([01 Storage layout](../01_storage_layout/lesson.md)). Catch the overflow that
slips through with an MPU no-access guard region below each stack (exercise 04), the ARMv8-M
stack-limit registers `MSPLIM`/`PSPLIM`, or at least `-fstack-protector` canaries, which detect
overwrites of a frame's return address when the function returns.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| recursion on an MCU | stack depth depends on input data: hard faults in the field (exercise 06) |
| a large local array in a deep call chain | silent overflow into `.bss` or another task's stack |
| `va_arg(ap, float)` or `va_arg(ap, char)` | undefined behaviour: the argument was promoted |
| walking a `va_list` twice without `va_copy` | undefined behaviour |
| returning or storing the address of a local | dangling pointer; ASan reports stack-use-after-return when enabled |
| a big struct passed by value in a hot loop | hidden copies, high stack use |
| an exception frame assumed to be 32 bytes with the FPU active | wrong PC and LR in crash logs |
| stack sized from a test run only | the untested path is the one that overflows |
| an MPU guard smaller than the largest frame | a single big frame jumps over it |
| changing SP from C code | the compiler's frame disappears under it: use assembly |

## 5. MISRA / CERT lens

- MISRA C forbids recursion, directly or indirectly, precisely so that stack depth can be bounded
  statically, and it forbids `<stdarg.h>` (variadic functions) because their arguments can't be
  type-checked. Logging code that needs `printf`-style formatting is a documented deviation.
- MISRA also disallows variable-length arrays, another source of unbounded stack use.
- **CERT C:** DCL30-C (don't let a pointer to a local outlive it), MEM05-C (avoid large stack
  allocations), and the recommendation to check `va_arg` types (EXP47-C: don't call `va_arg`
  with an argument of the incorrect type).

## 6. Interview questions

1. **[CORE]** What happens, at the machine level, when one C function calls another on a Cortex-M?
   <details><summary>Answer</summary>

   The caller puts the first four arguments in r0-r3 (more on the stack), executes `BL`, which
   stores the return address in LR and branches. The callee's prologue pushes LR and any r4-r11
   it uses, and lowers SP for locals. It returns its result in r0, restores registers and returns
   by popping into PC or with `BX LR`. The stack stays 8-byte aligned at call boundaries.
   </details>
2. **[CORE]** What does a Cortex-M push on exception entry, and why those registers?
   <details><summary>Answer</summary>

   r0-r3, r12, LR, PC and xPSR (plus s0-s15 and FPSCR with an active FPU, often lazily). Those are
   exactly the registers AAPCS lets a function clobber, so a handler written in C preserves the
   rest itself. LR is set to EXC_RETURN, which tells the core how to unstack on return.
   </details>
3. How do you find where a HardFault happened?
   <details><summary>Answer</summary>

   In the handler, use bit 2 of EXC_RETURN to pick MSP or PSP, read the stacked frame: the stacked
   PC is the faulting instruction and the stacked LR the caller. Read CFSR (and MMFAR or BFAR if
   their valid bits are set) for the cause, HFSR for escalation. Log it, with the frame, to no-init
   RAM or flash, then reset.
   </details>
4. **[CORE]** How do you size a task's stack and detect overflow?
   <details><summary>Answer</summary>

   Static analysis (`-fstack-usage` plus the call graph, plus interrupt nesting overhead) for the
   bound, stack painting for the measured high-water mark under worst-case tests, and a margin.
   Detect overflow with an MPU guard region or stack-limit registers (immediate fault), the RTOS's
   overflow check or canaries (detected later).
   </details>
5. Why is recursion discouraged in embedded code?
   <details><summary>Answer</summary>

   Its depth depends on data, so the worst-case stack can't be bounded statically, and there's no
   memory protection to stop an overflow on many MCUs. Rewrite with an explicit, statically sized
   work stack, or bound the depth and prove it.
   </details>
6. What are the default argument promotions, and where do they matter?
   <details><summary>Answer</summary>

   In calls to variadic functions (and to unprototyped ones), `char`, `short` and `bool` become
   `int` and `float` becomes `double`. `va_arg` must name the promoted type, and `printf("%f")`
   takes a `double` for that reason.
   </details>
7. What is the red zone, and why does kernel or interrupt code disable it?
   <details><summary>Answer</summary>

   On System V x86-64, a leaf function may use 128 bytes below RSP without moving it. An interrupt
   handled on the same stack would overwrite that data, so kernels compile with `-mno-red-zone`.
   AAPCS has no red zone, which is one reason Cortex-M exceptions can stack onto the current
   stack.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Calling conventions in numbers](exercises/01_warmup_abi_quiz/README.md) |
| 02 | warm-up | implement | [Variadic functions: `va_list`, promotions and `va_copy`](exercises/02_warmup_variadic_functions/README.md) |
| 03 | core | implement | [Worst-case stack depth from `-fstack-usage` and a call graph](exercises/03_core_worst_case_stack/README.md) |
| 04 | core | implement | [An MPU guard region below a stack](exercises/04_core_mpu_stack_guard/README.md) |
| 05 | core | implement | [Decode a Cortex-M fault: the stacked frame and the CFSR](exercises/05_core_fault_frame_decode/README.md) |
| 06 | core | find the bug | [The flood fill that eats the stack](exercises/06_core_find_bug_recursive_flood_fill/README.md) |
| 07 | interview | implement | [A minimal `snprintf` for a small target](exercises/07_interview_mini_printf/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _03_stack_frames --output-on-failure
```

## 8. Further reading

- Arm, *Procedure Call Standard for the Arm Architecture (AAPCS)* (free): register usage, stack
  alignment, argument passing and return values.
- H. J. Lu et al., *System V Application Binary Interface: AMD64 Architecture Processor
  Supplement* (free): the x86-64 calling convention and the red zone.
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. (Newnes,
  2014): the material on exception stacking, EXC_RETURN, the MPU and fault handling.
- Arm, application note *AN209: Using Cortex-M3/M4/M7 Fault Exceptions* (free): fault status
  registers and a fault handler that decodes the stacked frame.
- GCC manual (free): `-fstack-usage`, `-fstack-protector` and `-Wstack-usage=`.
