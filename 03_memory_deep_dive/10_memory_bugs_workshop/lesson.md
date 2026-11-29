# Memory bugs workshop: find, explain, fix

## 1. Why it matters

Memory bugs are the most expensive bugs in C: they corrupt data far from their cause, appear only
under particular timing or input, and on a microcontroller they rarely crash cleanly. This
workshop is practice in the whole loop: recognise the symptom, pick the tool that turns it into a
precise report, read the report, fix the root cause, and leave a test behind. Each exercise is a
realistic embedded bug.

## 2. Mental model

```
 symptom (far away, intermittent)            precise report (at the bug)
 ──────────────────────────────────          ─────────────────────────────────────────────
 "variable changes by itself"     ──tool──►  heap-buffer-overflow WRITE of size 1 at buf+9
 "data half from next message"               allocated by ... ; freed by ... ; accessed by ...
 "hard fault after minutes"                  canary damaged in block from logger.c:42

 bug classes, by lifetime and bounds:
   bounds    overflow / off-by-one / wrong sizeof / truncated size      (exercises 01, 04, 06)
   lifetime  use after free / stale pointer after realloc / slot reuse  (exercises 03, 05)
             dangling pointer to a local / double free / leak           (exercise 07)
   contents  uninitialised read / misaligned access
```

The common thread: memory has an **owner** and a **size** at every moment. Every bug here breaks
one of the two.

## 3. Core concepts

### 3.1 Choose the tool by bug class
| Bug class | Host tool | On target |
|---|---|---|
| heap/stack/global overflow | ASan | debug heap canaries, MPU guard regions, DWT watchpoint on the victim address |
| use after free, double free | ASan | debug heap with fill patterns and quarantine; pool double-free checks |
| uninitialised read | Valgrind Memcheck, Clang MSan | fill patterns (0xCD) in RAM at boot and on allocation |
| leak | LSan (part of ASan), Valgrind | heap high-water mark, pool in-use counters at known idle points |
| signed overflow, misaligned access, bad shift | UBSan | UsageFault traps (UNALIGNED, DIVBYZERO enabled in CCR) |
| stack overflow | ASan (partly), `-fstack-usage` | stack painting, MPU guard or PSPLIM ([02 Stack frames](../02_stack_frames_and_calling_conventions/lesson.md)) |

Static analysis catches some before running: GCC's `-fanalyzer`, `clang --analyze`, cppcheck.

### 3.2 Reading an ASan report
The first line names the bug and the access (`heap-use-after-free ... WRITE of size 4`). Then
three stacks: where the bad access happened, where the memory was freed (for lifetime bugs), and
where it was allocated. The shadow-byte map at the bottom shows the neighbourhood: `fa` heap redzone,
`fd` freed memory, `f1`-`f3` stack redzones. Read the access stack for *where*, the allocation
stack for *which object*, and the free stack for *who gave it back too early*. The demo
[examples/demo_ub_use_after_realloc.c](examples/demo_ub_use_after_realloc.c) produces one.

### 3.3 When there's no ASan: a debug heap
On target, wrap the allocator ([examples/debug_heap.c](examples/debug_heap.c)): a header with a
magic number and size, a trailing canary, `0xCD` fill on allocation and `0xDD` on free, freed
blocks kept in quarantine for a while. Overruns break canaries, double frees find the freed magic,
and stale reads see `0xDDDDDDDD`, which is unmistakable in a debugger. The same idea applies to
pools: an in-use flag per slot turns a double release into a counted error (exercise 07).

### 3.4 Patterns behind the bugs
- **Sizes:** `sizeof ptr` instead of `sizeof *ptr` (exercise 01); a narrowing cast that silences
  a warning without making the value fit (exercise 04); count versus count-plus-terminator
  (exercise 06).
- **Lifetimes:** pointers into a block kept across `realloc` (exercise 03); a slot handed back
  before its reader is done (exercise 05); unclear ownership at an API boundary (exercise 07).
  Name the owner in every API comment, and keep offsets instead of pointers into growable
  buffers.

### 3.5 The workshop method
1. Reproduce with the smallest input, under the sanitizer build (`asan-ubsan` preset).
2. Read the report fully; find the object and its owner.
3. Fix the cause, not the symptom: a bigger buffer doesn't fix an off-by-one.
4. Turn the reproduction into a test, ideally one that also fails without sanitizers (guard bytes,
   content checks, as the tests in this topic do).
5. Search for the same pattern elsewhere: these bugs come in families.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| testing only the debug build | many memory bugs are silent without a sanitizer |
| "fixing" an overflow by enlarging the buffer | the off-by-one remains, now harder to see |
| suppressing a sanitizer report as a false positive without proof | real bugs hidden |
| freeing a pointer, then nulling a *copy* of it | the original still dangles |
| `(uint16_t)` cast on a size to silence `-Wconversion` | silent truncation and under-allocation |
| releasing a pool slot before the consumer is done | data overwritten under the reader |
| ownership undocumented at an API boundary | double frees on one path, leaks on another |
| reading a freed block to "check" it in production code | undefined behaviour itself |
| relying on a debug heap's fill pattern in release builds | different behaviour in the field |

## 5. MISRA / CERT lens

- MISRA C restricts dynamic memory (the standard library allocation functions are not to be used
  in most profiles), which removes whole classes of lifetime bugs, and its rules on pointer
  arithmetic and array bounds target the rest. Pools and static allocation still need ownership
  discipline, as exercises 05 and 07 show.
- **CERT C:** MEM30-C (do not access freed memory), MEM31-C (free dynamically allocated memory when
  no longer needed), MEM35-C (allocate sufficient memory), ARR30-C (do not form or use out-of-bounds
  pointers), INT31-C (integer conversions must not lose data), STR31-C (guarantee space for the
  terminator), EXP33-C (do not read uninitialised memory).

## 6. Interview questions

1. **[CORE]** How would you track down memory corruption that shows up as a variable changing
   "by itself"?
   <details><summary>Answer</summary>

   Reproduce under ASan on the host if the code can run there. On target, look at the map file for
   what sits just before the victim (the likely overflowing object), set a hardware watchpoint (DWT)
   on the victim's address to stop at the corrupting write, add canaries or an MPU guard, and
   check stack high-water marks in case it's a stack overflow.
   </details>
2. **[CORE]** What do use-after-free bugs look like in firmware that never calls `malloc`?
   <details><summary>Answer</summary>

   A buffer or pool slot returned to its pool while someone still uses it, a pointer to a local
   variable kept after the function returned, a DMA still writing into a buffer that was reused.
   The fix is the same: clear ownership, and release only when the last user is done.
   </details>
3. What does AddressSanitizer detect, and what doesn't it?
   <details><summary>Answer</summary>

   Out-of-bounds accesses on heap, stack and globals; use after free; double and invalid frees;
   use after return or scope (with options); leaks (via LSan). It doesn't detect uninitialised reads
   (use MSan or Valgrind), data races (TSan), or overflows that stay within one object (e.g. into
   the next field of a struct).
   </details>
4. Why is `realloc` dangerous for code that keeps pointers into the buffer?
   <details><summary>Answer</summary>

   It may move the block, freeing the old one, so every pointer into the old block dangles. Even if
   it didn't move this time, the code is wrong. Keep indices, or recompute pointers after every
   growth.
   </details>
5. How would you design a debug allocator for an MCU?
   <details><summary>Answer</summary>

   Header with magic and size, trailing canary, fill patterns on allocate and free, a quarantine so
   freed blocks aren't immediately reused, a periodic or on-demand heap walk that checks every
   canary, and allocation-site tags (file and line) to blame the owner of a damaged block.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | find the bug | [The half-cleared configuration](exercises/01_warmup_half_cleared_config/README.md) |
| 02 | warm-up | quiz | [Name the bug from its symptom](exercises/02_warmup_symptom_quiz/README.md) |
| 03 | core | find the bug | [The log that loses its lines](exercises/03_core_find_bug_stale_pointer_after_realloc/README.md) |
| 04 | core | find the bug | [The IMU log that tramples the heap](exercises/04_core_find_bug_truncated_size/README.md) |
| 05 | core | find the bug | [The command that changes while you read it](exercises/05_core_find_bug_slot_released_early/README.md) |
| 06 | core | find the bug | [One byte too far](exercises/06_core_find_bug_hex_off_by_one/README.md) |
| 07 | core | find the bug | [Who frees the packet?](exercises/07_core_find_bug_ownership/README.md) |
| 08 | interview | quiz | [Code review: find every memory bug](exercises/08_interview_code_review/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _03_memory_bugs --output-on-failure
```

## 8. Further reading

- Konstantin Serebryany et al., "AddressSanitizer: A Fast Address Sanity Checker", USENIX ATC 2012
  (free): how shadow memory and redzones work.
- Google, *AddressSanitizer* wiki and *Sanitizers* documentation (free): report format, options
  such as `detect_stack_use_after_return`, and the shadow-byte legend.
- Valgrind documentation, *Memcheck: a memory error detector* (free): uninitialised-value
  tracking and leak kinds.
- SEI CERT, *C Coding Standard* (free online): the MEM, ARR, STR and INT rules referenced above.
- Jack Ganssle, *The Art of Designing Embedded Systems*, 2nd ed. (Newnes, 2008): debugging
  strategies and defensive techniques for firmware without a host toolchain's sanitizers.
