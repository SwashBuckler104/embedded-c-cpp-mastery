# `memcpy`, `memmove`, `memset` and the string functions

## 1. Why it matters

Copying bytes is the most frequently executed library operation in firmware: DMA buffer
staging, packet assembly, image tiles, ring-buffer wraps. "Write `memcpy`. Now handle overlap.
Now make it fast." is a standard embedded interview sequence, because it tests pointers,
alignment, aliasing, undefined behaviour and performance thinking all at once.

## 2. Mental model

Three contracts:

| Function | Contract | Overlap |
|---|---|---|
| `memcpy(dst, src, n)` | copy n bytes, return dst | **forbidden** (parameters are `restrict`) |
| `memmove(dst, src, n)` | copy n bytes as if via a temporary buffer | allowed in any direction |
| `memset(dst, c, n)` | fill n bytes with `(unsigned char)c` | n/a |

Why direction matters for `memmove`:

```
 dst = src + 2 (shift right), copy 6 bytes forward:
   step:   src  A B C D E F . .
   i=0     dst  A B A D E F . .     wrote A over C ...
   i=2          A B A B E F . .     ... then read the overwritten C slot: smeared
 copy BACKWARDS instead (last byte first): each byte is read before anything overwrites it.

 rule: dst <= src or no overlap -> forward;  dst inside (src, src+n) -> backward
```

Speed comes from moving whole words, and doing so needs alignment:

```
 dst = 0x1003, n = 100, word W = 8
 [5 bytes prologue][ 11 aligned 8-byte words ][7 bytes tail]
    0x1003..1007      0x1008 ... 0x105F          0x1060..1066
 Only possible when (dst ^ src) & (W-1) == 0: both reach alignment at the same time.
```

## 3. Core concepts

### 3.1 Byte loops through `unsigned char *`
`void *` can't be dereferenced or used in arithmetic in standard C. Convert to
`unsigned char *`. Character types are also the types allowed to access any object's bytes
(the strict-aliasing exception). See [exercise 01](exercises/01_warmup_byte_memcpy/exercise.c).

### 3.2 `restrict`
`void *memcpy(void *restrict dst, const void *restrict src, size_t n)` promises that, for the
call's duration, the two regions are accessed only through those pointers. The compiler may
then keep loaded values in registers, vectorise freely, and ignore possible overlap. Breaking
the promise is UB. [examples/demo_ub_memcpy_overlap.c](examples/demo_ub_memcpy_overlap.c)
shows ASan reporting `memcpy-param-overlap`. ASan only sees it when `memcpy` is really
*called*: small constant-size copies are inlined as a few moves.

### 3.3 Choosing the direction (`memmove`)
From [examples/overlap_demo.c](examples/overlap_demo.c). Comparing `dst < src` with relational
operators is only defined within one object. Libraries compare `(uintptr_t)` values, which is
implementation-defined but correct on flat address spaces.

### 3.4 Word copies: alignment and aliasing
From [examples/word_copy_walkthrough.c](examples/word_copy_walkthrough.c). Accessing a `char`
buffer through `uintptr_t *` normally violates strict aliasing (`05_strict_aliasing`). GCC and
Clang provide `__attribute__((may_alias))` on a typedef for this case:

```c
typedef uintptr_t __attribute__((may_alias)) word_t;  /* may alias anything, like char */
```

The body is then `*dw++ = *sw++` on aligned pointers (exercises 04 and 07). Different
misalignments need shift-and-merge, or unaligned loads on CPUs that support them.

### 3.5 Strings
- `strlen` walks to the NUL, so a missing terminator means reading off the end.
- `strcpy` has no bound. It's banned by most coding standards.
- `strncpy` is **not** a safe `strcpy`: it doesn't terminate when the source is too long, and
  it zero-pads the rest of the buffer. GCC flags the classic misuse with
  `-Wstringop-truncation` (exercise 08).
- Bounded and always terminated: `snprintf(dst, size, "%s", src)` (standard, and its return
  value detects truncation) or `strlcpy` (BSD, in POSIX since 2024).

### 3.6 On a microcontroller
- Newlib-nano's `memcpy` is small and byte-oriented, chosen for size. Full newlib and
  ARM-optimised libraries use `LDM`/`STM` word bursts.
- For large copies a DMA memory-to-memory channel frees the CPU (with cache maintenance on
  M7: clean the source, invalidate the destination).
- GCC may turn your hand-written copy loop into a call to `memcpy`
  (`-ftree-loop-distribute-patterns`). Inside your own implementation *of* `memcpy`, or in
  startup code before the library is usable, that causes infinite recursion or a crash. Build
  such code with `-ffreestanding` or `-fno-tree-loop-distribute-patterns`.

## 4. Pitfalls and UB

| Mistake | Consequence | Caught by |
|---|---|---|
| `memcpy` with overlapping ranges | direction-dependent garbage | ASan `memcpy-param-overlap` (when really called) |
| Arithmetic on `void *` | GNU extension, non-standard | `-Wpedantic` (`-Wpointer-arith`) |
| Word access through `uint32_t *` on a char buffer | misalignment and aliasing UB | UBSan `alignment`; aliasing not caught |
| Comparing with `char` instead of `unsigned char` in `memcmp` | wrong order for bytes ≥ 0x80 on signed-char targets | tests on x86 (hidden on ARM) |
| `strncpy` with bound = buffer size | missing terminator, over-read later | `-Wstringop-truncation`, ASan |
| `memset` of a secret just before free | dead-store elimination removes it | nothing; use `memset_explicit` (C23) or `explicit_bzero` |
| `memcmp` on structs | padding bytes are unspecified | review |

## 5. MISRA / CERT lens

- **MISRA C:2012, standard library rules (21.x).** Some `<string.h>` uses are restricted (for
  example, the arguments to `memcmp` and `memcpy` must be pointers to compatible types, and
  `memcmp` must not be used to compare null-terminated strings). The intent is that every copy
  stays within bounds and the types make sense.
- MISRA C forbids restrict-qualified pointer *declarations* in application code (advisory),
  because the guarantee is easy to break and can't be checked.
- **CERT C, STR rules.** Guarantee sufficient storage and a terminator for strings. Don't pass a
  non-terminated array to a string function.
- **CERT C, ARR rule.** Don't add or subtract a scaled integer from a pointer in a way that
  leaves the object.
- **CERT C, MSC rule.** Beware compiler optimisations that remove security-relevant `memset`
  calls.

## 6. Interview questions

1. **[CORE]** What's the difference between `memcpy` and `memmove`?
   <details><summary>Answer</summary>

   `memmove` handles overlapping regions (as if copying through a temporary). `memcpy` requires
   disjoint regions, which lets it skip the direction check and copy in any order or block
   size. Using `memcpy` on overlap is UB.
   </details>
2. **[CORE]** Implement `memmove`. Why does the copy direction matter?
   <details><summary>Answer</summary>

   If `dst` lies inside `(src, src + n)`, a forward copy overwrites source bytes before reading
   them, so copy backwards from the end. Otherwise copy forwards. See exercise 03.
   </details>
3. **[CORE]** How would you make `memcpy` faster? What can go wrong?
   <details><summary>Answer</summary>

   Copy words (or vector registers) instead of bytes: a byte prologue to reach alignment, an
   aligned word body, then a byte tail. It needs equal misalignment (or shift-merge or
   unaligned loads), must avoid strict-aliasing violations (`may_alias`), and must never touch
   bytes outside the ranges. For huge copies, use DMA or non-temporal stores.
   </details>
4. **[CORE]** What does `restrict` mean?
   <details><summary>Answer</summary>

   A promise that during the pointer's lifetime the object it accesses is reached only through
   it (or pointers derived from it). It enables optimisations such as vectorisation and
   register caching that overlap would make unsafe. Violating it is UB.
   </details>
5. Why is `strncpy` not a safe `strcpy`? What is?
   <details><summary>Answer</summary>

   It leaves no NUL when the source is at least `n` long, and it pads with zeros otherwise.
   Use `snprintf(dst, size, "%s", src)` (standard, reports truncation) or `strlcpy`.
   </details>
6. Why must `memcmp` compare `unsigned char`?
   <details><summary>Answer</summary>

   The standard defines the ordering on `unsigned char`. With plain `char` (signed on x86),
   0x80 compares less than 0x01.
   </details>
7. Can the compiler replace your copy loop with a `memcpy` call? Why does that matter?
   <details><summary>Answer</summary>

   Yes (loop idiom recognition). Inside an implementation of `memcpy` itself, or in startup code
   before the C library is usable, that's a recursion or a crash. Use `-ffreestanding` or
   `-fno-tree-loop-distribute-patterns`.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [memcpy, one byte at a time](exercises/01_warmup_byte_memcpy/exercise.c) |
| 02 | warm-up | implement | [memset](exercises/02_warmup_memset/exercise.c) |
| 03 | core | implement | [memmove: overlap-safe](exercises/03_core_memmove/exercise.c) |
| 04 | core | implement | [A word-at-a-time memcpy](exercises/04_core_word_memcpy/exercise.c) |
| 05 | core | implement | [strlen, strcpy, strlcpy](exercises/05_core_string_functions/exercise.c) |
| 06 | core | find the bug | [memcmp that sorts 0x80 before 0x01](exercises/06_core_find_bug_memcmp_sign/exercise.c) |
| 07 | interview | implement | [A word-at-a-time memmove](exercises/07_interview_word_memmove/exercise.c) |
| 08 | interview | find the bug | [strncpy is not a safe strcpy](exercises/08_interview_find_bug_strncpy/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Kernighan & Ritchie, *The C Programming Language*, 2nd ed., Section 5.5 "Character Pointers
  and Functions" (`strcpy` variants) and Appendix B3 `<string.h>`.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the chapter on characters and
  strings.
- P. J. Plauger, *The Standard C Library* (Prentice Hall): the `<string.h>` implementation
  chapter.
- Agner Fog, *Optimizing subroutines in assembly language* (free): the section on fast memory
  copy.
- SEI CERT C Coding Standard: STR rules (free online).
