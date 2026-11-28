# Compiler flags and warnings as a teaching tool

## 1. Why it matters

The cheapest bug is the one the compiler rejects. GCC and Clang can find shadowed variables,
truncating conversions, signed/unsigned comparisons, format mismatches, missing `break`s and
forgotten enum cases. In firmware these are the bugs that ship, because they compile and pass
bench tests. Flags also decide what the optimiser assumes, which is why code with undefined
behaviour "works in debug, breaks in release".

## 2. Mental model

```
              your code
                  │
   ┌──────────────┴──────────────┐
   │  diagnostics (-W...)        │   static checks: they don't change the generated code
   │  -Wall -Wextra -Wshadow ... │   -Werror turns them into a hard gate
   └──────────────┬──────────────┘
                  │
   ┌──────────────┴──────────────┐
   │  code generation (-O, -f...)│   -O0/-Og/-O2/-Os decide what the optimiser may assume
   │  -fno-strict-aliasing, ...  │   and how hard it uses UB ("this can't overflow")
   └──────────────┬──────────────┘
                  │
   ┌──────────────┴──────────────┐
   │  instrumentation            │   -fsanitize=..., -fstack-protector, _FORTIFY_SOURCE:
   │                             │   checks added to the binary, run-time cost
   └─────────────────────────────┘
```

`-Wall` is not "all warnings", and `-Wextra` isn't either. Several of the most useful checks
(`-Wshadow`, `-Wconversion`, `-Wdouble-promotion`, `-Wcast-qual`) must be named explicitly. This
repository's baseline, set in `cmake/EmbCourse.cmake`, is:

```
-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror
(C++ adds -fno-exceptions -fno-rtti)
```

## 3. Core concepts

### 3.1 Warnings that find real bugs
[examples/warnings_find_bugs.c](examples/warnings_find_bugs.c) shows each one next to its fix,
with the GCC 11 diagnostic:

| Flag | Catches | In |
|---|---|---|
| `-Wshadow` | an inner declaration hiding an outer one (`uint32_t total = ...` inside a loop) | neither |
| `-Wconversion` | narrowing that can lose data (`uint8_t len = strlen(s)`) | neither |
| `-Wsign-compare` | `int` vs `size_t` comparisons (`-1 >= needed` is true) | `-Wextra` (C), `-Wall` (C++) |
| `-Wformat` | `printf` argument types | `-Wall` |
| `-Wimplicit-fallthrough` | missing `break` | `-Wextra` (GCC); must be named in Clang |
| `-Wparentheses` | `if (x = 0)`, `a & b == c` | `-Wall` |
| `-Wswitch` | an enum constant missing from a `switch` without `default` | `-Wall` |
| `-Wdouble-promotion` | `float` silently computed as `double` (slow on single-precision FPUs) | neither |
| `-Wcast-qual` | casting away `const` | neither |
| `-Wundef` | `#if TYPO_FLAG` silently evaluating to 0 | neither |

Exercises 01 and 02 drill this table.

### 3.2 Fix the code, not the warning
A warning is a question: "did you mean this?". Answering with a cast says yes without thinking.
Exercise 04 is a TLV encoder where `(uint8_t)strlen(s)` and `(int)cap` silenced two warnings and
introduced two bugs. The right approach (exercise 03) is to keep the wide type until a value is
range-checked, then narrow it with a cast whose safety is obvious from the line above. When a
warning really is a false positive, silence it as narrowly as possible:

```c
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsizeof-array-argument"   /* why, in a comment */
...one line...
#pragma GCC diagnostic pop
```

This course uses that pattern only in demos of deliberate mistakes.

### 3.3 Optimisation levels, and why UB "works in debug"
| Level | Use |
|---|---|
| `-O0` | debugging: every variable in memory, code follows the source line by line |
| `-Og` | debugging with light optimisation |
| `-O2` | release on hosts and many MCUs |
| `-Os` / `-Oz` | flash-limited MCUs |
| `-O3` | aggressive inlining and vectorisation: measure before using it |

The optimiser is allowed to assume your program has no undefined behaviour. So
`if (a + b < a)` (with `b > 0`) is provably false, and both GCC and Clang delete it at `-O2`. GCC
deletes it even at `-O0`, while Clang `-O0` happens to "work". Exercise 05 compiles exactly these
checks at `-O2`, and they all return false. The fix is never "use `-O0`": it's to remove the UB.
`-fwrapv` and `-fno-strict-aliasing` turn two classes of UB into defined behaviour, at a small cost.

### 3.4 Flags become macros
[examples/flags_and_predefined_macros.c](examples/flags_and_predefined_macros.c) is compiled with
`-O2 -DNDEBUG -DBOARD_REV=3`, and checks `__OPTIMIZE__`, `NDEBUG` (which deletes `assert` *and the
side effects inside it*), and `BOARD_REV`. `gcc -dM -E -x c /dev/null` lists every predefined
macro: `__GNUC__`, `__STDC_VERSION__`, `__x86_64__` or `__ARM_ARCH`, `__ARM_FP` and more. Firmware
uses them for per-target code.

### 3.5 Hardening and size flags for embedded builds
- `-ffunction-sections -fdata-sections -Wl,--gc-sections`: the linker drops unreferenced code
  and data, often saving 10-30% of flash.
- `-fstack-protector-strong`: a canary between local arrays and the return address, checked
  on return.
- `-D_FORTIFY_SOURCE=2`: checked versions of `memcpy`, `strcpy` and friends when the compiler
  knows the buffer size (glibc, with optimisation).
- `-flto`: cross-file inlining and dead code removal. It can change timing-sensitive code, so
  review it with the map file.
- `-g` costs nothing in the image (debug info isn't loaded onto the target), so keep it on in
  release builds and archive the `.elf` for post-mortem debugging.

### 3.6 Reading diagnostics
GCC and Clang print `file:line:col: kind: message [-Wflag]`. Under `-Werror`, GCC writes
`[-Werror=flag]` and Clang `[-Werror,-Wflag]`. Notes that follow (`note: in expansion of macro
'X'`) point at the real cause inside a macro. Exercise 06 parses these lines for a CI report that
counts warnings by flag.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| building with `-w` or without `-Wall` | every bug in this table compiles silently |
| `-Werror` with no fixed compiler version in CI | a toolchain upgrade breaks the build with new warnings; pin the version, upgrade deliberately |
| silencing warnings with casts | the warning disappears, the bug stays (exercise 04) |
| file-wide `#pragma GCC diagnostic ignored` | hides future bugs in the whole file |
| "it works at `-O0`" | UB the optimiser exploits at `-O2` (exercise 05) |
| side effects inside `assert()` | they disappear with `NDEBUG` |
| mixing objects built with different `-f` ABI flags (`-fshort-enums`, `-mfloat-abi`) | link succeeds, run-time corruption; the ARM linker warns about mismatched attributes |
| `float` constants without `f` on a single-precision FPU | software double arithmetic: slow, and much larger code |

## 5. MISRA / CERT lens

- **MISRA C:2012** requires that there are no language extensions without documentation and that
  the code conforms to a single standard version (Rules 1.1-1.2, Directive 1.1 on
  implementation-defined behaviour). Projects document the exact compiler, version and flags as
  part of the safety case, because the meaning of the code depends on them.
- In practice, a clean build under a strict warning set is the usual precondition before a
  project even runs a MISRA checker: compiler warnings are the cheapest static analysis there is.
- **CERT C:** compile cleanly at high warning levels (MSC00-C, a recommendation), and don't rely on
  undefined behaviour: the "works in debug" checks of exercise 05 violate INT32-C.

## 6. Interview questions

1. What warning flags do you build with, and why isn't `-Wall` enough?
   <details><summary>Answer</summary>

   `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion` (plus `-Wdouble-promotion`,
   `-Wcast-qual` and `-Wundef` for firmware), with `-Werror` in CI on a pinned compiler. `-Wall`
   leaves out shadowing, implicit narrowing, signed/unsigned conversion, float promotion and
   casting away `const`, all common sources of embedded bugs.
   </details>
2. Code works at `-O0` and fails at `-O2`. What do you suspect?
   <details><summary>Answer</summary>

   Undefined behaviour the optimiser exploits: signed overflow checks after the fact, strict
   aliasing violations, uninitialised variables, out-of-bounds accesses, missing `volatile` on
   memory shared with an ISR or DMA, or data races. Then timing changes exposing races. Tools:
   UBSan/ASan, `-fno-strict-aliasing` as a diagnostic (not a fix), and reading the generated
   assembly.
   </details>
3. What does `-ffunction-sections -fdata-sections -Wl,--gc-sections` do?
   <details><summary>Answer</summary>

   Each function and object gets its own section, so the linker can garbage-collect sections that
   nothing references. That's typically a large flash saving in firmware that links big libraries.
   Keep interrupt handlers and anything referenced only from the linker script with `KEEP()`.
   </details>
4. Is it OK to ship release firmware with `-g`?
   <details><summary>Answer</summary>

   Yes. Debug information lives in non-loaded ELF sections, so the flash image (`objcopy -O binary`)
   is identical. Keep the `.elf` with symbols for every release so crash dumps can be decoded.
   </details>
5. How do you silence a warning you've decided is a false positive?
   <details><summary>Answer</summary>

   As locally as possible: `#pragma GCC diagnostic push`/`ignored "-W..."`/`pop` around the line,
   with a comment explaining why, or restructure the code so the warning disappears for a good
   reason. Never with a blanket `-w`, a file-wide pragma, or an unexplained cast.
   </details>
6. What is `-fno-strict-aliasing`, and would you use it?
   <details><summary>Answer</summary>

   It tells the compiler that pointers of different types may refer to the same memory, which
   disables type-based alias analysis. It makes type-punning code (common in drivers and network
   stacks) safe, at a modest optimisation cost. The Linux kernel builds with it. Prefer writing
   aliasing-correct code with `memcpy`, but it's a reasonable safety net for legacy code.
   </details>
7. Why does `float y = x * 2.0;` matter on a Cortex-M4F?
   <details><summary>Answer</summary>

   `2.0` is a `double`, so `x` is promoted and the multiply runs in software double precision
   (the M4F's FPU is single precision only), which is tens of times slower and pulls in library
   code. Write `2.0f`, and enable `-Wdouble-promotion` to catch the rest.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which warning flag catches it?](exercises/01_warmup_flag_for_snippet_quiz/README.md) |
| 02 | warm-up | quiz | [On by default, `-Wall`, `-Wextra`, or neither?](exercises/02_warmup_wall_or_wextra_quiz/README.md) |
| 03 | core | implement | [Conversion-clean sensor arithmetic](exercises/03_core_conversion_clean_arithmetic/README.md) |
| 04 | core | find the bug | [The casts that silenced the warnings](exercises/04_core_find_bug_casts_that_hide_bugs/README.md) |
| 05 | core | find the bug | [The overflow checks that vanish in release builds](exercises/05_core_find_bug_works_only_at_O0/README.md) |
| 06 | core | implement | [Parse compiler diagnostics for a CI warning report](exercises/06_core_parse_diagnostics/README.md) |
| 07 | interview | quiz | [What does each build flag do?](exercises/07_interview_build_flags_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R compiler_flags --output-on-failure
```

## 8. Further reading

- The GCC manual (free, gcc.gnu.org/onlinedocs/gcc): "Options to Request or Suppress Warnings",
  "Options That Control Optimization", and "Program Instrumentation Options".
- The Clang documentation (free, clang.llvm.org/docs): "Diagnostic flags in Clang" lists every
  warning and its group.
- John Regehr, "A Guide to Undefined Behavior in C and C++" (blog series, 2010), and Chris Lattner,
  "What Every C Programmer Should Know About Undefined Behavior" (LLVM blog, 2011): why optimisers
  exploit UB.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch Press, 2024): the chapter on debugging,
  testing and analysis, including compiler flags and warnings.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on compiler
  options, code size and optimisation for constrained targets.
