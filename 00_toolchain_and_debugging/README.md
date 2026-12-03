# 00 · Toolchain and debugging

The tools every other module relies on: how source becomes an image, how to make the compiler
find bugs for you, how to drive a debugger, what each sanitizer catches, how to read the
assembly the compiler produced, and how a firmware project's CMake build is put together. Study
it alongside module 01. It's the toolbox, not a prerequisite gate.

**Prerequisites:** you can write and compile a small C program from a terminal.

## Topics

- [ ] [01 The compilation pipeline](01_compilation_pipeline/README.md): preprocess, compile, assemble, link; object files, `nm`, `objdump`, `readelf`, `size`, ELF
- [ ] [02 Compiler flags and warnings](02_compiler_flags_and_warnings/README.md): what `-Wall`/`-Wextra` leave out, fixing rather than silencing, optimisation levels and UB, hardening flags
- [ ] [03 GDB essentials](03_gdb_essentials/README.md): breakpoints, watchpoints, backtraces, memory, debugging over SWD, HardFault decoding
- [ ] [04 Sanitizers and Valgrind](04_sanitizers_and_valgrind/README.md): how ASan, UBSan, TSan, MSan and Memcheck work, reading reports, poisoning custom pools
- [ ] [05 Reading generated assembly](05_reading_assembly/README.md): calling conventions, x86-64 and Thumb-2 idioms, what the optimiser does, reading fault PCs
- [ ] [06 CMake for firmware projects](06_cmake_for_firmware/README.md): targets and usage requirements, options, generator expressions, presets, tests, cross-compiling

Tick a box when you can solve that topic's interview-level exercises from a blank file without
hints.

## Working through a topic

Open the topic's `README.md`: it gives the study order (lesson, then examples, then
exercises) and the commands. Every example and exercise is one C file you build and run
with a single command, for example:

```sh
cd 01_compilation_pipeline/examples
gcc -std=c17 -Wall -Wextra -g where_things_live.c -o where_things_live && ./where_things_live
```

Exercises print a `PASS` or `FAIL` line for each check. You're done when every line says
`PASS`.
