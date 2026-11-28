# Sanitizers and Valgrind: what each one catches

## 1. Why it matters

Memory errors and undefined behaviour rarely crash where they happen. An overflow corrupts a
neighbour, which misbehaves minutes later. A freed block is reused, and a stale pointer reads
someone else's data. Sanitizers turn these silent bugs into an immediate report with both stack
traces: where it went wrong, and where the memory came from. Firmware can't run sanitizers on
the MCU, which is exactly why embedded teams host-test their hardware-independent logic under
them. Every test in this course runs that way.

## 2. Mental model

```
 AddressSanitizer: shadow memory, 1 shadow byte per 8 application bytes
   application  [ hdr ][ 12-byte block    ][ redzone ][ next block ...
   shadow                  00      04        fa fa fa
                           |       |         └ poisoned: any access is reported
                           |       └ only the first 4 of these 8 bytes are addressable
                           └ all 8 bytes addressable
   every load/store is compiled as:  if (shadow[addr >> 3] says poisoned) report();
   free() poisons the block and keeps it in quarantine, so a use after free hits poison

 UndefinedBehaviorSanitizer: an inline check before each risky operation
   a + b  ->  if (overflow) report("signed integer overflow"); result = a + b;

 ThreadSanitizer: vector clocks per thread, a shadow cell per 8 bytes of memory
   two accesses, at least one a write, not ordered by happens-before -> "data race"

 Valgrind Memcheck: runs the UNMODIFIED binary on a synthetic CPU
   tracks addressability AND definedness of every bit -> uninitialised reads, leaks
   no recompilation; 10-50x slower
```

| Tool | Finds | Cost | Needs |
|---|---|---|---|
| ASan (+ LSan) | heap/stack/global overflow, use after free/return/scope, double free, leaks | ~2x time, 2-3x memory | `-fsanitize=address` |
| UBSan | signed overflow, bad shifts, misalignment, null, array bounds, float-cast overflow | small | `-fsanitize=undefined` (+ `float-cast-overflow` on GCC) |
| TSan | data races, lock-order inversions | 5-15x time, 5-10x memory | `-fsanitize=thread`, not combinable with ASan |
| MSan | uninitialised reads | ~3x | Clang only; *every* linked library instrumented |
| Valgrind Memcheck | invalid heap access, uninitialised reads, leaks | 10-50x | nothing: any binary |

## 3. Core concepts

### 3.1 Reading an ASan report
Exercise 02 walks through a real one, which has the same layout every time:

```
ERROR: AddressSanitizer: heap-buffer-overflow on address 0x50200000001c ...  <- kind
WRITE of size 6 at 0x50200000001c thread T0                                 <- access
    #0 ... in __interceptor_memcpy                                           <- inside the tool
    #1 ... in frame_append frames.c:15                                       <- YOUR faulting line
    #2 ... in main frames.c:23
0x50200000001c is located 0 bytes to the right of 12-byte region ...        <- where, relative to what
allocated by thread T0 here:
    #1 ... in frame_new frames.c:8                                           <- the object's origin
Shadow bytes around the buggy address:
=>0x0a047fff8000: fa fa 00[04]fa fa ...                                      <- the poison map
```

For use-after-free there's a third stack, "freed by thread T0 here". With
`detect_stack_use_after_return=1` (baked into this course's test harness), ASan also catches
returning a pointer to a local.

### 3.2 What ASan reports, demonstrated
| Demo | Report |
|---|---|
| [demo_ub_double_free.c](examples/demo_ub_double_free.c) | `attempting double-free` |
| [demo_ub_leak.c](examples/demo_ub_leak.c) | `LeakSanitizer: detected memory leaks` |
| [demo_ub_stack_use_after_scope.c](examples/demo_ub_stack_use_after_scope.c) | `stack-use-after-scope` |
| [01 UB demos](../../01_c_foundations/10_undefined_behaviour/lesson.md) | heap-use-after-free, out of bounds, signed overflow, shifts, null |

These demos are built at `-O0`, and each one says why in its header. At `-O2`, Clang deleted the
unused `malloc`/`free` pairs entirely, GCC deleted the leaking allocation, and for a related program
GCC removed overflowing stores to a block that was freed right after. The bug was still in the
source, but not in the binary, so the sanitizer had nothing to see. A sanitizer checks the paths a
run executes, *as compiled in that build*. Run your tests under sanitizers in more than one
configuration, and never treat a clean run as proof.

### 3.3 Leaks: LeakSanitizer and Valgrind
LSan runs at exit and scans memory, the stacks and registers for pointers to each live block.
Anything unreachable is reported. A stale copy of a lost pointer in a register or a dead stack slot
hides a leak: Clang 14 reports 2 of the 3 leaks in the demo for exactly that reason. Valgrind sees the
same leak in any binary:

```
==PID== Conditional jump or move depends on uninitialised value(s)
==PID==    at 0x10919D: decide (uninit.c:7)
==PID==    by 0x1091E2: main (uninit.c:16)
==PID== 64 bytes in 1 blocks are definitely lost in loss record 1 of 1
==PID==    at 0x4848899: malloc (in .../vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x109202: main (uninit.c:17)
```

The first finding, an uninitialised read, is invisible to ASan. Clang's MSan reports it too, with
`-fsanitize-memory-track-origins` pointing at the `malloc` that created the undefined bytes. Error
paths are where leaks hide (exercise 06). In C, a single `goto fail` cleanup path is the idiom.

### 3.4 Custom allocators are invisible: poison them
ASan understands `malloc`, the stack and globals. A fixed-block pool carved from a static array, the
standard embedded allocator, is one big valid object, so use after free inside it goes unreported.
The manual poisoning API fixes that ([examples/asan_aware_pool.c](examples/asan_aware_pool.c),
exercise 05):

```c
#include <sanitizer/asan_interface.h>
ASAN_POISON_MEMORY_REGION(block, size);     /* in pool_free: any access is now reported */
ASAN_UNPOISON_MEMORY_REGION(block, size);   /* in pool_alloc */
```

Combine that with fill patterns that work in every build (`0xCD` fresh, `0xDD` freed, as many RTOS and
vendor allocators do) and validation of the pointers passed to `free`. Exercise 04 shows the payoff:
freeing list nodes while iterating is a crash in the debug build, and an exact report under ASan.
One trap, which this course's own first attempt fell into: re-initialising a pool must *unpoison*
before writing the fill pattern, or the pool trips its own poison.

### 3.5 Options and workflow
- Options: `ASAN_OPTIONS=detect_leaks=1:detect_stack_use_after_return=1:halt_on_error=1`,
  `UBSAN_OPTIONS=print_stacktrace=1`, `TSAN_OPTIONS=second_deadlock_stack=1`. A program can bake in
  defaults with `__asan_default_options()`, which `common/test/emb_test_main.c` does.
- `-fno-omit-frame-pointer` and `-g` give readable stack traces, and `-fno-sanitize-recover`
  makes UBSan abort on the first error, so tests fail.
- On recent kernels, `vm.mmap_rnd_bits=32` breaks TSan and older ASan at start-up. This repository's
  presets run tests under `setarch -R` to disable address randomisation for the test process only.
- Embedded: run unit and integration tests of hardware-independent code (protocols, parsers, control
  laws, state machines, allocators) on the host under ASan+UBSan and TSan. On target, use the MPU,
  stack canaries, fill patterns and the fault handler of
  [03 GDB essentials](../03_gdb_essentials/lesson.md).

## 4. Pitfalls and UB

| Pitfall | Consequence |
|---|---|
| "ASan is clean, so there are no memory bugs" | only executed paths, only as compiled in that build |
| testing only at `-O0` or only at `-O2` | each level hides a different subset (deleted accesses, stack slot reuse) |
| ASan with a custom allocator and no poisoning | use after free inside the pool is invisible |
| expecting ASan to find uninitialised reads | it doesn't: use MSan (Clang) or Valgrind |
| MSan with uninstrumented libraries | floods of false reports |
| combining `-fsanitize=address,thread` | rejected: separate builds |
| ignoring LSan in long-running services | the leak that only matters after a week of uptime |
| running Valgrind on an ASan build | they conflict: Valgrind needs an uninstrumented binary |
| setting a breakpoint in GDB with LSan enabled | LSan doesn't work under ptrace: set `detect_leaks=0` while debugging |

## 5. MISRA / CERT lens

- MISRA's approach is preventive: Directive 4.12 bans dynamic memory allocation, and rules on
  pointer arithmetic and array bounds remove the conditions for many of these bugs. Dynamic
  analysis complements that by checking what static rules can't prove. Safety standards (ISO 26262,
  IEC 61508) list run-time error detection and memory checking among recommended verification
  methods.
- **CERT C:** MEM30-C (don't access freed memory), MEM31-C (free dynamically allocated memory when it's
  no longer needed), MEM34-C (only free memory allocated dynamically), ARR30-C (don't form or use
  out-of-bounds pointers), EXP33-C (don't read uninitialised memory). Each has a sanitizer that
  detects violations at run time.

## 6. Interview questions

1. How does AddressSanitizer work?
   <details><summary>Answer</summary>

   The compiler instruments every load and store with a check of shadow memory: one shadow byte
   describes 8 application bytes (all addressable, the first k addressable, or a kind of poison). The
   runtime puts redzones around heap blocks, stack variables and globals, poisons freed memory, and
   holds freed blocks in quarantine so a use after free hits poison. On a bad access it prints the
   faulting stack and the allocation (and free) stacks. The cost is roughly 2x time and 2-3x memory.
   </details>
2. Which tool would you use for an uninitialised-variable bug, and why not ASan?
   <details><summary>Answer</summary>

   ASan tracks addressability, not definedness. Use MSan (Clang, all code instrumented) or Valgrind
   Memcheck (any binary, slower). Compiler warnings (`-Wuninitialized`, `-Wmaybe-uninitialized`) and
   GCC 12+/Clang `-ftrivial-auto-var-init=pattern` help too.
   </details>
3. Can you use sanitizers on a microcontroller?
   <details><summary>Answer</summary>

   Not the standard ones: they need an OS, lots of memory and runtime libraries. The practice is to
   host-test hardware-independent logic under ASan/UBSan/TSan with the hardware simulated or mocked.
   On target, use the MPU (guard regions, no-execute RAM), stack painting and canaries, allocator
   fill patterns and checks, and a fault handler that records state. Some projects use KASAN-like
   ports on bigger cores.
   </details>
4. How do you make a custom pool allocator work with ASan?
   <details><summary>Answer</summary>

   Call `ASAN_POISON_MEMORY_REGION` on blocks when they're freed (and on redzones between blocks), and
   `ASAN_UNPOISON_MEMORY_REGION` when allocating. Guard it with a feature check (`__SANITIZE_ADDRESS__`
   or `__has_feature(address_sanitizer)`) so it compiles to nothing otherwise. Add fill patterns and
   double-free checks for builds without ASan.
   </details>
5. Your tests pass under ASan but the release build crashes. How is that possible?
   <details><summary>Answer</summary>

   The faulty path didn't run in the tests, or the optimised build behaves differently (UB the
   optimiser exploits, inlining changing stack layout, accesses removed or added). It could also be
   a race that only TSan or a different timing reveals, an uninitialised read (invisible to ASan),
   or a bug in code the tests don't link (hardware drivers). Run tests at both `-O0` and `-O2`
   under sanitizers, and add fuzzing to explore paths.
   </details>
6. What's the difference between Valgrind and ASan?
   <details><summary>Answer</summary>

   Valgrind translates and runs the unmodified binary on a synthetic CPU, tracking every byte's
   addressability and definedness: no rebuild, but 10-50x slower, and weak on stack and global
   overflows. ASan is compile-time instrumentation: much faster, catches stack, global and heap
   errors precisely, but needs a rebuild and doesn't track definedness.
   </details>
7. Why can't you combine ASan and TSan?
   <details><summary>Answer</summary>

   Each needs its own shadow memory layout and its own runtime interception of allocation and
   threading. Use separate builds: this repository has `asan-ubsan` and `tsan` presets, and CI runs
   both.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which tool catches it?](exercises/01_warmup_which_tool_quiz/README.md) |
| 02 | warm-up | quiz | [Read an AddressSanitizer report](exercises/02_warmup_read_asan_report/README.md) |
| 03 | core | find the bug | [Multi-frame reassembly that trusts the sender](exercises/03_core_find_bug_reassembly_overflow/README.md) |
| 04 | core | find the bug | [Freeing list nodes while walking the list](exercises/04_core_find_bug_free_while_iterating/README.md) |
| 05 | core | implement | [Make a fixed-block pool visible to the sanitizers](exercises/05_core_sanitizer_aware_pool/README.md) |
| 06 | core | find the bug | [The configuration loader that leaks on bad input](exercises/06_core_find_bug_leak_on_error_path/README.md) |
| 07 | interview | quiz | [Sanitizer and Valgrind trade-offs](exercises/07_interview_tool_tradeoffs_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R sanitizers_and_valgrind --output-on-failure
```

## 8. Further reading

- Konstantin Serebryany et al., "AddressSanitizer: A Fast Address Sanity Checker" (USENIX ATC 2012):
  the design of shadow memory, redzones and quarantine.
- The Clang documentation (free, clang.llvm.org/docs): the AddressSanitizer, ThreadSanitizer,
  MemorySanitizer, UndefinedBehaviorSanitizer and LeakSanitizer pages, including run-time options and
  the manual poisoning interface.
- The google/sanitizers wiki on GitHub (free): AddressSanitizer flags, algorithm and "Manual
  Poisoning" pages.
- The Valgrind User Manual (free, valgrind.org/docs/manual): chapter 4, "Memcheck: a memory error
  detector".
- SEI CERT C Coding Standard (free online): MEM30-C, MEM31-C, MEM34-C, ARR30-C, EXP33-C.
