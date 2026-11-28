# Reading generated assembly

## 1. Why it matters

You don't need to write assembly to be a strong embedded engineer, but you do need to read it.
"Is this `volatile` access really a load every time?", "Did the compiler turn my division into a
multiply?", "Why is this ISR 40 cycles longer than expected?", "Which line was the faulting PC on?"
All of these are answered in the listing, in seconds, once you can read it. Interviewers for
low-level roles often put a listing on the screen and ask what it does.

## 2. Mental model

A compiled function is a short program over a handful of registers. Arguments arrive in fixed
registers, the result leaves in one, memory is touched only by explicit loads and stores, and
control flow is compares plus conditional branches.

```
                    System V x86-64 (Linux)          AAPCS (32-bit Arm, Cortex-M)
 arguments          rdi rsi rdx rcx r8 r9, then stack r0 r1 r2 r3, then stack
 return value       rax (rdx:rax for 128-bit)          r0 (r1:r0 for 64-bit)
 return address     pushed on the stack by call        lr (r14), set by bl
 callee-saved       rbx rbp r12-r15                    r4-r11
 scratch            rax rcx rdx rsi rdi r8-r11         r0-r3, r12
 stack alignment    16 bytes at a call                 8 bytes at a public call
 syntax (GCC)       AT&T: op  src, dst                 op  dst, src1, src2
                    movl 4(%rdi), %eax                 ldr r0, [r0, #4]
```

Reading recipe: (1) find where each argument comes in; (2) find the loop, a backward branch to a
label; (3) map loads and stores back to variables using the offsets; (4) find what ends up in the
return register.

## 3. Core concepts

### 3.1 Getting a listing
```sh
gcc -O2 -S -fno-asynchronous-unwind-tables -fcf-protection=none file.c -o -   # assembly, no noise
objdump -d --no-show-raw-insn -S build/debug/<target>       # disassembly interleaved with source (-g)
arm-none-eabi-gcc -O2 -mcpu=cortex-m4 -mthumb -S file.c -o -
arm-none-eabi-objdump -d fw.elf | less                      # what's actually in flash
```

Compiler Explorer (godbolt.org) shows both side by side, colour-coded per source line, for any
compiler and target. It's the fastest way to answer "what does this compile to?".

### 3.2 Recognising C constructs
From [examples/asm_tour.c](examples/asm_tour.c), with real GCC 11 x86-64 and GCC 10 Cortex-M4 output:

| C | x86-64 | Cortex-M4 |
|---|---|---|
| `return s->value;` (offset 4) | `movl 4(%rdi), %eax` | `ldr r0, [r0, #4]` |
| `for (...) s += v[i];` | `addl (%rdi), %eax` / `addq $4, %rdi` / `cmpq` / `jne` | `ldr r2, [r3, #4]!` / `add r0, r0, r2` / `bne` |
| `while (!(REG & 0x20))` (volatile) | `movl 1073811456, %eax` / `testb $32, %al` / `je` | `ldr r3, [r2]` / `lsls r3, r3, #26` / `bpl` |
| 5th argument | in `r8` | `ldr r0, [sp]` |
| `five(1,2,3,4,5) * 2` | `movl $30, %eax` | `movs r0, #30` |

Things to notice: array indexing turns into a moving pointer, the M4 tests bit 5 by shifting it
into the sign flag (`lsls #26`, then `bpl`), constants that don't fit an instruction come from a
*literal pool* after the function (`ldr r2, .L12`), and a call with constant arguments can vanish
entirely.

### 3.3 What the optimiser does to your code
- **Strength reduction:** `x / 3` becomes `umull` by `0xAAAAAAAB` and a shift (exercises 04 and
  06). `x * 8` becomes a shift, and `i * 4` disappears into the addressing mode.
- **Branch removal:** `abs` via `neg` plus `cmovs` (exercise 03), and `setg` turning a comparison
  into 0 or 1.
- **Hoisting and deletion:** a load whose value "can't change" moves out of the loop, and a loop
  with no observable effect is deleted. Exercise 05's polling loop compiles at `-O2` to *no loop
  at all*: GCC stores `max_spins` to the output and returns `false`, because nothing it can see
  modifies the flag. `volatile` (for a signal handler or ISR) or atomics (for threads) restore the
  load on every iteration.
- **Inlining and constant folding:** small functions disappear into their callers, so a
  breakpoint on them may never be hit.

### 3.4 Thumb-2 essentials for Cortex-M
- Mostly 16-bit instructions with 32-bit extensions; the `s` suffix (`adds`, `lsls`) sets flags.
- Loads and stores: `ldr`/`str` (word), `ldrh`/`ldrsh` (halfword, unsigned/signed), `ldrb`/`ldrsb`;
  addressing `[rn, #imm]`, `[rn, #imm]!` (pre-index with writeback), `[rn], #imm` (post-index).
- Calls: `bl func` (sets `lr`). Return: `bx lr`, or `pop {..., pc}` if `lr` was saved.
  Prologue: `push {r4-r7, lr}`.
- Conditional execution: `it`/`ite` blocks, and `cbz`/`cbnz` (compare with zero and branch
  forward).
- DSP and saturation on the M4: `ssat`, `usat`, `qadd`, `smlal`, `sxth`, `uxtb`.
- Exceptions: entry pushes eight registers automatically, and the handler is a normal AAPCS
  function, which is why Cortex-M ISRs can be plain C.

### 3.5 Reading a fault PC
A HardFault record gives a PC (see [03 GDB essentials](../03_gdb_essentials/lesson.md)). Map it to
source with `arm-none-eabi-addr2line -e fw.elf -f 0x08001240`, or find it in
`arm-none-eabi-objdump -d -S fw.elf`. Then read the instructions around it: the faulting `ldr`, and
which register held the bad address.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| reading `-O0` output to judge performance | `-O0` spills every variable; read the build you ship |
| expecting a load per iteration from a non-volatile flag | hoisted or deleted (exercise 05) |
| assuming source order equals instruction order | the compiler reorders independent operations; only `volatile` accesses, atomics and barriers order memory |
| benchmarking code the optimiser removed | the "fast" result measures nothing: use the result, or an asm barrier |
| confusing AT&T and Intel operand order | `mov %eax, %ebx` (AT&T) copies eax into ebx; Intel writes `mov ebx, eax` |
| forgetting Thumb addresses are odd | function pointers have bit 0 set; the instruction is at the even address |
| `-g` changes the code? | it doesn't: debug info lives in separate sections (see [02 Compiler flags](../02_compiler_flags_and_warnings/lesson.md)) |

## 5. MISRA / CERT lens

- **MISRA C:2012** requires assembly language to be encapsulated and isolated (Directive 4.3), in
  dedicated functions or files with a C interface, so the rest of the code stays analysable.
  Reading the compiler's output is how teams verify that critical sequences (register writes with
  required ordering, critical sections) came out as intended.
- Safety standards ask for evidence that the compiler doesn't introduce errors: a qualified
  toolchain, or object-code verification for the most critical parts (DO-178C level A requires
  analysis of object code not directly traceable to source).
- **CERT C:** don't rely on unspecified ordering (EXP30-C), and use `volatile` for objects accessed
  by signal handlers (SIG31-C, with `volatile sig_atomic_t`).

## 6. Interview questions

1. Here's `movl $3435973837, %edx; imulq %rdx, %rax; shrq $35, %rax`. What does it compute?
   <details><summary>Answer</summary>

   Unsigned division by 10: 3435973837 is `0xCCCCCCCD = ceil(2^35 / 10)`, so taking the 64-bit
   product and shifting right by 35 gives `floor(x / 10)` exactly for every 32-bit `x`. Compilers use
   a multiply by a scaled reciprocal because division costs 20-40 cycles.
   </details>
2. Where are function arguments on x86-64 Linux and on Cortex-M?
   <details><summary>Answer</summary>

   System V x86-64: `rdi, rsi, rdx, rcx, r8, r9`, then the stack, with the result in `rax`. AAPCS:
   `r0-r3`, then the stack, with the result in `r0` (`r0:r1` for 64-bit). On Arm the return address
   is in `lr`. On x86 it's on the stack.
   </details>
3. How do you check that the compiler didn't optimise away your register poll?
   <details><summary>Answer</summary>

   Read the listing (`-S`, `objdump -d`, Compiler Explorer). There must be a load from the register
   address *inside* the loop. If the load is before the loop, or the loop is gone, the access isn't
   `volatile` (or the pointer type lost the qualifier).
   </details>
4. What does `push {r4, r5, lr}` at the start of a Cortex-M function tell you?
   <details><summary>Answer</summary>

   The function uses callee-saved registers `r4` and `r5`, which it must restore, and it calls other
   functions, so it must save `lr`. Expect `pop {r4, r5, pc}` at the end, which restores the
   registers and returns in one instruction. It also costs 12 bytes of stack.
   </details>
5. Why might `-O2` code have no loop where your C has one?
   <details><summary>Answer</summary>

   The compiler proved the loop has no observable effect (no volatile accesses, I/O or used result),
   computed the result directly (sum formulas, popcount idioms), unrolled it fully, or vectorised it.
   If the loop was meant to wait for hardware, the waited-on object isn't `volatile`.
   </details>
6. How would you find which source line a HardFault PC belongs to?
   <details><summary>Answer</summary>

   `arm-none-eabi-addr2line -e fw.elf -f -i <pc>` (with `-g` in the build), or search the PC in
   `arm-none-eabi-objdump -d -S fw.elf`. For imprecise bus faults the PC is *after* the culprit,
   so read the preceding stores. `info line *0x...` in GDB does the same.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [What does each instruction do?](exercises/01_warmup_instruction_quiz/README.md) |
| 02 | warm-up | quiz | [Calling conventions on x86-64 and Cortex-M](exercises/02_warmup_calling_convention_quiz/README.md) |
| 03 | core | implement | [Write the C for an x86-64 listing](exercises/03_core_c_from_x86_listing/README.md) |
| 04 | core | implement | [Write the C for a Cortex-M4 listing](exercises/04_core_c_from_thumb_listing/README.md) |
| 05 | core | find the bug | [The loop that never sees the interrupt](exercises/05_core_find_bug_hoisted_poll/README.md) |
| 06 | interview | implement | [Divide by a constant without dividing](exercises/06_interview_divide_by_constant/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R reading_assembly --output-on-failure
```

## 8. Further reading

- Randal E. Bryant and David R. O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed.
  (Pearson, 2016): chapter 3, "Machine-Level Representation of Programs" (x86-64, AT&T syntax,
  procedures and the stack).
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. (Newnes,
  2014): the instruction set chapters and the exception stacking sequence.
- Arm, *Procedure Call Standard for the Arm Architecture* (AAPCS, free) and the *System V Application
  Binary Interface, AMD64 Architecture Processor Supplement* (free).
- Henry S. Warren, *Hacker's Delight*, 2nd ed. (Addison-Wesley, 2012): chapter 10, "Integer Division
  by Constants".
- Matt Godbolt, Compiler Explorer (godbolt.org), and his talk "What Has My Compiler Done for Me
  Lately?" (CppCon 2017).
