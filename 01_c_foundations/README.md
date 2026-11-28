# 01 · C foundations

The C that every later module builds on, taught the way the machine sees it: objects in
memory, addresses, types that decide how many bytes an access touches, and the exact places
where the language stops guaranteeing anything.

**Prerequisites:** you can write and compile a small C program.
[Module 00](../00_toolchain_and_debugging/README.md) (toolchain, debugger and sanitizers) is
useful alongside.
**Language:** C17 (`-std=c17`), strict warnings, `-Werror`.

## Topics

`[CORE]` marks the core interview topics (indexed in
[11_interview_prep/core_topics](../11_interview_prep/core_topics/README.md)).

- [ ] [01 Types, integer sizes, promotion and conversions](01_types_and_conversions/lesson.md): `<stdint.h>`, promotion, signed/unsigned mixing, overflow, float-to-int
- [ ] [02 Operators, precedence traps and sequencing](02_operators_and_sequencing/lesson.md): the three precedence traps, `*p++`, short-circuiting, unsequenced UB, division and modulo
- [ ] [03 Pointers and arrays](03_pointers_and_arrays/lesson.md) `[CORE]`: decay, `sizeof`, pointer arithmetic, one past the end
- [ ] [04 Strings](04_strings/lesson.md): literals vs arrays, NUL termination, `snprintf` truncation, `<ctype.h>`, in-place parsing, NMEA checksums, `itoa`
- [ ] [05 `const`, `volatile` and reading declarations](05_const_volatile_declarations/lesson.md) `[CORE]`
- [ ] [06 Structs, unions, enums and bit-fields](06_structs_unions_enums/lesson.md): initialisers, shallow copies, tagged unions, enums as indices, flexible arrays, linked lists
- [ ] [07 Function pointers, callbacks and dispatch tables](07_function_pointers/lesson.md): syntax, `void *` context, `qsort` comparators, command shells, table-driven FSMs, re-entrant timers
- [ ] [08 `static`, `extern`, linkage and translation units](08_static_extern_linkage/lesson.md) `[CORE]`
- [ ] [09 The preprocessor](09_preprocessor/lesson.md): macro rules, `do { } while (0)`, `#`/`##`, X-macros, conditional compilation, firmware asserts
- [ ] [10 Undefined behaviour](10_undefined_behaviour/lesson.md) `[CORE]`: catalogue, sanitizers, how the optimiser exploits it

Tick a box when you can solve that topic's interview-level exercises from a blank file without
hints.

## Working through a topic

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R pointers_and_arrays   # your attempts (fail until solved)
ctest --preset asan-ubsan -L solution -R pointers_and_arrays   # reference solutions
```
