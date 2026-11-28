# 00 · Toolchain and debugging

The tools every other module relies on: how source becomes an image, how to make the compiler
find bugs for you, how to drive a debugger, what each sanitizer catches, how to read the
assembly the compiler produced, and how this repository's CMake build works. Study it alongside
module 01. It's the toolbox, not a prerequisite gate.

**Prerequisites:** you can write and compile a small C program from a terminal.

## Topics

- [ ] [01 The compilation pipeline](01_compilation_pipeline/lesson.md): preprocess, compile, assemble, link; object files, `nm`, `objdump`, `readelf`, `size`, ELF
- [ ] [02 Compiler flags and warnings](02_compiler_flags_and_warnings/lesson.md): what `-Wall`/`-Wextra` leave out, fixing rather than silencing, optimisation levels and UB, hardening flags
- [ ] [03 GDB essentials](03_gdb_essentials/lesson.md): breakpoints, watchpoints, backtraces, memory, debugging over SWD, HardFault decoding
- [ ] [04 Sanitizers and Valgrind](04_sanitizers_and_valgrind/lesson.md): how ASan, UBSan, TSan, MSan and Memcheck work, reading reports, poisoning custom pools
- [ ] [05 Reading generated assembly](05_reading_assembly/lesson.md): calling conventions, x86-64 and Thumb-2 idioms, what the optimiser does, reading fault PCs
- [ ] [06 CMake for this repository](06_cmake_for_this_repo/lesson.md): targets and usage requirements, options, generator expressions, presets, cross-compiling, how this repo discovers its exercises

Tick a box when you can solve that topic's interview-level exercises from a blank file without
hints.

## Working through a topic

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R compilation_pipeline   # your attempts (fail until solved)
ctest --preset asan-ubsan -L solution -R compilation_pipeline   # reference solutions
```
