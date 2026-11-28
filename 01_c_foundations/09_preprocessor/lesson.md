# The preprocessor: macros, X-macros and conditional compilation

## 1. Why it matters

Firmware leans on the preprocessor more than most code: register addresses and bit masks,
per-board configuration, debug-only checks, assert macros that log file and line, generated
tables, and include guards in every header. The preprocessor is also the source of some of the
most baffling bugs, because it works on text, before the compiler knows anything about types,
precedence or evaluation.

## 2. Mental model

Translation runs in phases. The preprocessor finishes completely before the compiler sees a
single declaration:

```
 source.c ──► [1-3] splice lines (\), split into tokens, strip comments
          ──► [4]   PREPROCESS: #include (paste files), #define/#undef,
                    expand macros, #if/#ifdef/#else, #error, #pragma
          ──► [5-6] string literal escapes, join adjacent "lit" "erals"
          ──► [7]   COMPILE: parse, type-check, optimise   (sees no macros at all)
          ──► [8]   link
 gcc -E file.c   shows exactly what the compiler receives
```

Function-like macro expansion, step by step:

```
 #define SQ(x)  ((x) * (x))
 #define MAX(a, b) ((a) > (b) ? (a) : (b))

 MAX(SQ(i), j++)
   1. identify the arguments as token sequences:  a = SQ(i)    b = j++
   2. fully macro-expand each argument (unless it's next to # or ##):  a = ((i) * (i))
   3. substitute into the body:  ((((i) * (i))) > (j++) ? (((i) * (i))) : (j++))
   4. rescan the result for more macros (but never re-expand MAX inside itself)
   => j++ appears twice: evaluated twice whenever the else-branch is taken
```

## 3. Core concepts

### 3.1 The three rules for function-like macros
From [examples/macro_pitfalls.c](examples/macro_pitfalls.c):

1. **Parenthesise every parameter use and the whole body.** `SQUARE_BAD(1 + 2)` is `1 + 2 * 1 + 2`
   = 5, and `100 / SQUARE(5)` without the outer parentheses is `100 / 5 * 5` = 100.
2. **Multi-statement macros go inside `do { ... } while (0)`.** Without it,
   `if (x) LOG_BAD(e);` only guards the first statement (exercise 05). GCC's
   `-Wmultistatement-macros` (in `-Wall`) catches the unbraced case. Clang doesn't.
3. **Never pass arguments with side effects**, and document every macro that evaluates an
   argument more than once. `MAX(i++, j)` increments `i` twice, and `MIN(fifo_pop(), x)` pops two
   bytes (exercise 04). Reading a hardware register is a side effect.

When a function will do, use a `static inline` function: it has types, evaluates each argument
once, and is just as fast at `-O1` and above. Keep macros for what functions can't do:
stringising, token pasting, `__FILE__`/`__LINE__` capture, compile-time constants in `#if`, and
generating declarations.

### 3.2 `#`, `##` and the two-level trick
`#x` turns an argument into a string literal, and `a##b` pastes two tokens into one. Both act on
the argument **as written**, before it's expanded. To stringise or paste the *value* of a macro,
go through a second macro, which expands the argument first:

```c
#define STR(x)  #x
#define XSTR(x) STR(x)
#define FW_MAJOR 3
STR(FW_MAJOR)    /* "FW_MAJOR" */
XSTR(FW_MAJOR)   /* "3" */
```

Exercise 07 works through these rules, including self-referential macros, which never expand
inside themselves.

### 3.3 X-macros: one list, many tables
[examples/x_macros.c](examples/x_macros.c): define the list once as `PARAM_LIST(X)`, then expand
it with different `X` helpers to generate the enum, the name strings, and the defaults and limits
tables. Adding a parameter is one line, and the tables can't drift apart (exercise 03). This is
standard practice for error codes, register descriptions, state names and command tables.

### 3.4 Conditional compilation
[examples/conditional_compilation.c](examples/conditional_compilation.c): select code per target
(`__ARM_ARCH`, `__x86_64__`), per feature (`#if FEATURE_TELEMETRY`), or per build type. Two
habits help:

- Use `#if FLAG` with flags that always have a value (0 or 1), rather than `#ifdef FLAG`, and
  build with `-Wundef`: in `#if`, an undefined identifier silently evaluates to 0, so a typo
  disables code.
- Fail loudly with `#error "unsupported MCU"` in the final `#else`.

Too many `#if` branches make code that can't be tested in all its configurations. Prefer moving
the variation into separate files selected by the build system (see
[02 Embedded C: HAL design](../../02_embedded_c/README.md)).

### 3.5 Include guards and header hygiene
Every header needs `#ifndef NAME_H / #define NAME_H / ... / #endif` (or `#pragma once`, which is
non-standard but universally supported), so that including it twice is harmless. A header should
compile on its own (include what it uses), declare rather than define (see
[08 static, extern and linkage](../08_static_extern_linkage/lesson.md)), and keep macros it uses
internally `#undef`'d or clearly prefixed.

### 3.6 Predefined macros and assertions
`__FILE__`, `__LINE__` and `__func__` (the last is a predefined identifier, not a macro) let an
assert macro report where it fired (exercise 06). `__STDC_VERSION__` is `201710L` for C17.
`_Static_assert(cond, "msg")` checks at compile time, which is cheaper than any runtime check:
use it for struct sizes, table lengths and configuration limits. `NDEBUG` disables `<assert.h>`,
which is why an `assert(do_something())` with a side effect disappears from release builds.

## 4. Pitfalls and UB

| Code | What happens | Caught by |
|---|---|---|
| `#define SQ(x) x * x` | wrong precedence: `SQ(a + 1)` | review; `-Wparentheses` sometimes |
| `#define LOG(e) log(e); count++` under an unbraced `if` | second statement always runs | GCC `-Wmultistatement-macros`; not Clang |
| `MIN(read_reg(), x)` | the register is read twice | nothing |
| `assert(init_hw() == 0)` | `init_hw` vanishes with `NDEBUG` | review |
| `#if FEATURE_TELEMTRY` (typo) | silently 0 | `-Wundef` |
| `#ifdef DEBUG` when the build sets `-DDEBUG=0` | code enabled anyway | review; use `#if` |
| macro named like a function or variable | rewrites unrelated code | review; UPPER_CASE names |
| missing include guard | redefinition errors, or double definitions | compiler errors |
| `#define MASK 1 << 3` used as `x & MASK` | `x & 1 << 3` happens to work; `~MASK` doesn't | review |
| identifiers starting with `_` + capital, or `__` | reserved: UB to define them | `-Wreserved-identifier` (Clang) |

## 5. MISRA / CERT lens

- **MISRA C:2012** prefers functions to function-like macros (Directive 4.9, advisory). It
  requires macro parameters to be parenthesised when used in expressions (Rule 20.7), forbids
  arguments that look like preprocessing directives (Rule 20.6), restricts `#` and `##` (Rules
  20.10 and 20.11, advisory and required), requires `#if` expressions to use only defined
  identifiers (Rule 20.9), and requires every header to be protected against multiple inclusion
  (Directive 4.10). `#undef` is discouraged (Rule 20.5). The intent is that the code a reviewer
  reads is the code that's compiled.
- **CERT C, PRE rules:** parenthesise replacement lists and parameters (PRE01-C, PRE02-C),
  wrap multi-statement macros in `do { } while (0)` (PRE10-C), avoid side effects in arguments
  to unsafe macros (PRE31-C), and don't use preprocessor directives in invocations of
  function-like macros (PRE32-C).

## 6. Interview questions

1. What's wrong with `#define SQUARE(x) x*x`? Fix it. Is the fixed version fully safe?
   <details><summary>Answer</summary>

   `SQUARE(a + 1)` expands to `a + 1*a + 1`. The fix is `((x) * (x))`. It's still unsafe with side
   effects: `SQUARE(i++)` modifies `i` twice without a sequence point (UB), and `SQUARE(read())`
   calls `read` twice. A `static inline` function has neither problem.
   </details>
2. Why wrap macros in `do { ... } while (0)`?
   <details><summary>Answer</summary>

   It makes a multi-statement macro a single statement that requires a trailing semicolon, so it
   works under an unbraced `if`, and `if (c) M(); else ...` still parses. Plain braces `{ ... }`
   break the `else` case, because `{...};` ends the `if`.
   </details>
3. Macro vs `static inline` function vs `const` variable vs `enum`: when do you use each?
   <details><summary>Answer</summary>

   Use an inline function for computations (type-checked, single evaluation, debuggable). Use an
   `enum` or `const` for named constants (they have types and scopes, and are visible in the
   debugger; note that a `const int` isn't a constant expression in C for array sizes or `case`
   labels, but an `enum` is). Use a macro only for stringising, pasting, `__FILE__`/`__LINE__`,
   values needed in `#if`, conditional compilation, and code generation (X-macros).
   </details>
4. What do `#` and `##` do? Why do you need two levels to stringise a macro's value?
   <details><summary>Answer</summary>

   `#` makes a string literal of the argument, and `##` pastes two tokens. Both use the argument
   unexpanded, so `STR(VERSION)` gives `"VERSION"`. Passing through `XSTR(x) STR(x)` expands `x`
   first, because there it isn't an operand of `#`.
   </details>
5. What is an X-macro and what problem does it solve?
   <details><summary>Answer</summary>

   A list macro taking a "callback" macro, `LIST(X)` with entries `X(a, ...)`, expanded several
   times with different definitions of `X` to generate an enum, string tables, default values and
   so on. It keeps related tables in sync by construction.
   </details>
6. How would you write an assert for firmware?
   <details><summary>Answer</summary>

   A `do { if (!(c)) assert_fail(__FILE__, __LINE__, #c); } while (0)` macro, calling a handler
   that records file, line and expression (or a program counter or ID, to save flash) in a RAM
   area that survives reset, optionally breaks into the debugger (`__BKPT`), then resets. Also use
   `_Static_assert` for anything checkable at compile time. Never put side effects in the
   condition if asserts can be compiled out.
   </details>
7. What does `#if UNDEFINED_THING` evaluate to?
   <details><summary>Answer</summary>

   0: identifiers that aren't macros are replaced by 0 in `#if` expressions. A misspelt feature
   flag silently disables code. `-Wundef` warns.
   </details>
8. How do you see what the preprocessor produced?
   <details><summary>Answer</summary>

   `gcc -E file.c` (add `-dD` to keep `#define`s, or use `-dM -E - < /dev/null` to list predefined
   macros). Compiler Explorer shows preprocessed output too. That's the first step when a macro
   misbehaves.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Macro expansion](exercises/01_warmup_predict_macro_expansion/README.md) |
| 02 | warm-up | implement | [Write safe utility macros](exercises/02_warmup_safe_macros/README.md) |
| 03 | core | implement | [A parameter registry generated with X-macros](exercises/03_core_x_macro_parameters/README.md) |
| 04 | core | find the bug | [The UART that loses every other byte](exercises/04_core_find_bug_double_evaluation/README.md) |
| 05 | core | find the bug | [The fault counter that counts everything](exercises/05_core_find_bug_multi_statement_macro/README.md) |
| 06 | core | implement | [A firmware assert macro](exercises/06_core_custom_assert/README.md) |
| 07 | interview | predict the output | [`#`, `##` and expansion order](exercises/07_interview_predict_stringize_and_paste/README.md) |
| 08 | interview | implement | [A type-generic ring buffer generated by a macro](exercises/08_interview_generic_ring_buffer_macro/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _01_preprocessor --output-on-failure
```

## 8. Further reading

- ISO/IEC 9899:2018 (C17), final draft N2176: 5.1.1.2 (translation phases), 6.10
  (preprocessing directives), 6.10.3 (macro replacement, including 6.10.3.2 `#`, 6.10.3.3 `##`
  and 6.10.3.4 rescanning), 6.10.8 (predefined macro names).
- The GNU C Preprocessor manual (free, gcc.gnu.org/onlinedocs/cpp): the chapters on macros,
  especially "Macro Pitfalls" (duplication of side effects, swallowing the semicolon,
  self-referential macros, argument prescan).
- Jens Gustedt, *Modern C*, 3rd ed. (Manning): the sections on macros and type-generic
  programming.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch Press, 2024): the chapter on the
  preprocessor.
- SEI CERT C Coding Standard (free online): the PRE rule set.
