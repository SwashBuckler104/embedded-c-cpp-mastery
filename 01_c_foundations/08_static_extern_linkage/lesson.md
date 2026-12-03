# `static`, `extern`, linkage and translation units

## 1. Why it matters

A firmware image is dozens of `.c` files linked into one binary with a single global
namespace. `static` is C's only tool for making module state private, and `extern` is how
modules share on purpose. Getting it wrong leads to two copies of a "shared" tick counter,
modules corrupting each other's buffers, or link errors that appear only when someone adds a
file.

## 2. Mental model

The compiler sees one **translation unit** (TU) at a time: a `.c` file after the preprocessor
has pasted in its headers. It emits an object file with a symbol table. The **linker** then
matches each undefined symbol to exactly one definition.

```
 sensor.c ──(preprocess + compile)──> sensor.o            main.c ──> main.o
   symbol table:                                             symbol table:
     T sensor_push        (global: external linkage)           U sensor_push   (undefined: needs one)
     B g_sensor_samples   (global)                             U g_sensor_samples
     b s_window           (local:  internal linkage)           b s_window      (a DIFFERENT local object)
     t window_sum         (local)

                 linker: every U must match exactly one global T/D/B
                         local (lower-case) symbols never match anything outside their file
```

(`nm` letters: `T`/`t` code, `D`/`d` initialised data, `B`/`b` zero-initialised data, `U`
undefined. Upper case means global, lower case means local.)

Two properties are easy to confuse:

| Property | Question it answers | Values |
|---|---|---|
| **Linkage** | Can another TU (or another declaration) refer to this same name? | external, internal, none |
| **Storage duration** | How long does the object live? | static (whole program), automatic (block), allocated (heap), thread |

`static` sets **one or the other depending on where it is written**:

```
static uint32_t s_count;          /* file scope:  INTERNAL LINKAGE  (storage was already static)  */
void f(void) {
    static uint32_t calls;        /* block scope: STATIC STORAGE    (linkage stays none)          */
}
```

C++ adds a third meaning (a `static` class member belongs to the class, not to each object).
That is covered in `05_cpp_foundations`.

## 3. Core concepts

### 3.1 File-scope `static`: private module state
From [examples/module_private/sensor.c](examples/module_private/sensor.c):

```c
static int16_t s_window[WINDOW];   /* only sensor.c can see this */
static int32_t window_sum(void);   /* private helper */
```

Another TU may define its own `s_count`, and the two never collide
([main.c](examples/module_private/main.c)). In embedded C, the rule of thumb is:
**everything is `static` unless it is in the header**.

### 3.2 Block-scope `static`: state that survives between calls
From [examples/static_locals.c](examples/static_locals.c):

```c
static int rising_edge(int level) {
    static int prev;          /* lives in .bss, zeroed once at start-up */
    const int edge = level && !prev;
    prev = level;
    return edge;
}
```

The initialiser of a static local must be a constant expression in C, and it is applied once
before `main` (by the startup code copying `.data` or zeroing `.bss`), not on the first call.
This makes the function non-reentrant: two tasks or an ISR calling it share `prev`.

### 3.3 Declaration vs definition, and `extern`
- A **definition** creates the object: `uint32_t g_ticks;` or `uint32_t g_ticks = 0;`.
- A **declaration** only says it exists somewhere: `extern uint32_t g_ticks;`.
- Headers contain declarations. Exactly one `.c` contains the definition.

```c
/* tick.h */   extern volatile uint32_t g_ticks;   /* declaration */
/* tick.c */   volatile uint32_t g_ticks;          /* the one definition */
```

Since GCC 10 (`-fno-common` default), defining `uint32_t g_ticks;` in a header included twice
is a "multiple definition" link error. Writing `static` in the header "fixes" the error and
silently creates one copy per TU (exercise 04). That is worse, because it builds and is
wrong.

### 3.4 Functions
Functions have external linkage by default. `static` functions are private to their file and
let the compiler inline them aggressively, or remove them entirely if unused. `inline` in C is
subtle. Prefer `static inline` in headers, which gives each TU its own private copy and
avoids linker issues.

### 3.5 Header hygiene
- Include guards (`#ifndef X_H / #define X_H / #endif`) or `#pragma once`, to avoid
  redefinition when included twice.
- A header should compile on its own (include what it uses: `<stdint.h>` etc.).
- No object definitions and no non-inline function definitions in headers.
- Declare each external object or function in exactly one header, and include that header in
  the defining `.c` file too, so the compiler checks the declaration matches the definition.

## 4. Pitfalls and UB

| Mistake | Symptom |
|---|---|
| `static` variable in a header | each TU has its own copy, so updates "vanish" with no warning |
| Non-static definition in a header | "multiple definition" link error (GCC ≥ 10) |
| Declaration in one file disagrees with the definition (`extern int x;` vs `long x;`) | undefined behaviour; only LTO (`-flto`) may warn |
| Returning a pointer to a static buffer | second call overwrites the first result; not reentrant or thread-safe (exercise 05) |
| Static local used from ISR and task | shared state race; needs a critical section or a redesign |
| Relying on a static local's initialiser running "on first call" | in C it runs before main; only C++ has run-time dynamic init on first pass |
| Two modules both defining `uint8_t buffer[256]` without `static` | link error, or with `-fcommon` silently the same storage |

## 5. MISRA / CERT lens

- **MISRA C:2012, declarations and definitions (Rules 8.x).** Objects and functions with
  external linkage are declared once, in a header, and that header is included where they are
  defined. Anything used in only one TU gets internal linkage (`static`). An object used in
  only one function should be defined at block scope. Every declaration of an object uses the
  same storage-class specifier. *Why:* smaller scopes reduce coupling and let tools find
  inconsistent declarations.
- MISRA C also requires that identifiers in an inner scope do not hide identifiers in an outer
  scope (shadowing). `-Wshadow` enforces that here.
- **CERT C, DCL rules.** Declare identifiers with the most restrictive linkage that works, and
  don't declare the same identifier with conflicting linkage.

## 6. Interview questions

1. **[CORE]** What are the meanings of `static` in C?
   <details><summary>Answer</summary>

   At file scope, on a variable or function: internal linkage, so the name is private to the
   translation unit. At block scope, on a variable: static storage duration, so it lives for
   the whole program, is initialised once and keeps its value between calls, while the name
   stays local. (In C99 there's also `static` inside array parameter brackets,
   `void f(int a[static 4])`, meaning at least 4 elements. C++ adds static class members.)
   </details>
2. **[CORE]** Where is a static local variable stored and when is it initialised?
   <details><summary>Answer</summary>

   In `.data` if it has a non-zero initialiser, `.bss` otherwise, the same as globals. In C it
   is initialised before `main` by the startup code. It is not on the stack.
   </details>
3. **[CORE]** What's the difference between a declaration and a definition? What does `extern`
   do?
   <details><summary>Answer</summary>

   A definition allocates storage (or provides a function body). A declaration only introduces
   the name and type. `extern` makes a declaration refer to an object defined elsewhere. There
   must be exactly one definition across the program.
   </details>
4. Why is putting `static int x;` in a header a bug?
   <details><summary>Answer</summary>

   Every `.c` file that includes it gets its own private `x`. Writes in one module are
   invisible in another, and it compiles and links cleanly.
   </details>
5. Is a function with a static local variable reentrant? Thread-safe?
   <details><summary>Answer</summary>

   No and no, unless the static is read-only after initialisation or protected. An ISR or
   another task can run the function concurrently and both modify the shared variable.
   </details>
6. **[CORE]** Why mark helper functions `static` in firmware?
   <details><summary>Answer</summary>

   Encapsulation: no other module can call them or collide with their names. The compiler
   knows every call site, so it can inline them or drop unused ones, which saves flash. And it
   documents the module's real API.
   </details>
7. `const int d = 1;` at file scope: linkage in C vs C++?
   <details><summary>Answer</summary>

   External linkage in C, internal in C++. That's why C++ headers can define `const` and
   `constexpr` variables without multiple-definition errors, while C headers must use `extern`
   or `static const`.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [A message-ID generator](exercises/01_warmup_id_generator/exercise.c) |
| 02 | warm-up | predict | [Static locals and shadowing](exercises/02_warmup_predict_static_locals/exercise.c) |
| 03 | core | refactor | [Hide a module's state behind its interface](exercises/03_core_module_private_state/exercise/main.c) |
| 04 | core | find the bug | [The tick counter that never moves](exercises/04_core_find_bug_static_in_header/exercise/main.c) |
| 05 | core | find the bug | [Two calls, one static buffer](exercises/05_core_find_bug_static_buffer_return/exercise.c) |
| 06 | interview | implement | [Build a lookup table once, on first use](exercises/06_interview_lazy_crc_table/exercise.c) |
| 07 | interview | quiz | [Linkage and storage duration](exercises/07_interview_linkage_quiz/exercise.c) |

## 8. Further reading

- Kernighan & Ritchie, *The C Programming Language*, 2nd ed., Chapter 4 "Functions and Program
  Structure" (external variables, scope rules, static variables, header files).
- Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Chapter 7
  "Linking" (symbols, symbol resolution, static libraries).
- John R. Levine, *Linkers and Loaders*: the chapters on symbol management.
- Peter van der Linden, *Expert C Programming*: the chapter on linking.
- SEI CERT C Coding Standard: DCL rules on linkage (free online).
