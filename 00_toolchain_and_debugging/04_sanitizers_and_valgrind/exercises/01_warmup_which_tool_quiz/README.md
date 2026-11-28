# 01 · Warm-up · Quiz: which tool catches it?

**Type:** quiz · **Time:** 10 min

For each bug, name the **first-choice** tool that reports it reliably at run time:

- `asan`: AddressSanitizer (heap, stack and global out-of-bounds, use after free or return or
  scope, double free)
- `lsan`: LeakSanitizer (leaks at exit; part of ASan on Linux)
- `ubsan`: UndefinedBehaviorSanitizer (arithmetic UB, bad shifts, misaligned pointers, bounds of
  known-size arrays)
- `tsan`: ThreadSanitizer (data races, lock-order inversions)
- `msan`: MemorySanitizer (reads of uninitialised memory; Clang only)
- `valgrind`: Valgrind Memcheck (uninstrumented binaries: invalid heap accesses, uninitialised
  reads, leaks)
- `none`: none of these detect it reliably

| # | Bug |
|---|---|
| 1 | writing one element past the end of a `malloc`'d array |
| 2 | `int x = INT_MAX; x++;` |
| 3 | two threads incrementing a shared counter without a lock |
| 4 | branching on a local variable that was never initialised (Clang build available) |
| 5 | forgetting to `free` on an error path |
| 6 | `uint32_t v = 1u << 32;` with a run-time shift count |
| 7 | reading a struct member after `free(obj)` |
| 8 | the same bug as 4, but you only have a release binary built by someone else, without any sanitizer |
| 9 | `i = i++ + 1;` |
| 10 | dereferencing a `uint32_t *` that points to an odd address |
| 11 | a missing `volatile` on a flag set by an ISR (single-core MCU code tested on the host) |
| 12 | returning the address of a local variable and reading through it after the call |

Write one line per bug in [`answer.txt`](answer.txt), formatted like `1 asan`. The test stores
hashes, so it won't reveal the answers.

<details><summary>Hint 1</summary>

ASan doesn't track whether memory is initialised, only whether it's addressable. That's MSan's
job (instrumented builds) or Valgrind's (any binary, much slower).
</details>
<details><summary>Hint 2</summary>

Unsequenced modification is undefined, but no sanitizer models evaluation order. Only compiler
warnings catch it.
</details>
<details><summary>Hint 3</summary>

A missing `volatile` is a *compiler optimisation* problem, not a memory error or a race between
two threads that TSan can see. Review and reading the generated code find it.
</details>
