# Embedded C/C++ Mastery

A structured practice course in **C and C++ for embedded, systems and robotics engineers**.
Every topic has a lesson that builds a mental model of what the machine actually does,
runnable examples, and practice exercises that check themselves. The goal is
blank-file fluency: writing correct low-level code without autocomplete. It's also good
preparation for embedded, systems and robotics interviews. Anyone is welcome to use it for
their own development.

- **C is C**: embedded C lessons are plain C17, not C++ written with a C accent.
- **Embedded-strict builds**: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
  -Werror`, and C++ adds `-fno-exceptions -fno-rtti`.
- **Every claim is checked by code**: examples and reference solutions pass on GCC and Clang
  under AddressSanitizer, UndefinedBehaviorSanitizer and (for concurrency) ThreadSanitizer.
  Deliberate-UB demos are tested to produce exactly the sanitizer report the lesson quotes.
- **One file, one command**: every example and exercise is a single program with its own
  `main()`. No build system, no test framework: build it with `gcc` or `g++`, run it, read the
  output.
- **Runs on a laptop**: registers, interrupts and DMA are simulated on the host. FreeRTOS runs
  on its POSIX port. A Cortex-M4 linker script and startup code build with `arm-none-eabi-gcc`.

## Quick start

You need GCC (on Ubuntu: `sudo apt install build-essential`). Pick a topic, go into one of
its exercise folders, and build and run the exercise:

```sh
cd 01_c_foundations/03_pointers_and_arrays/exercises/01_warmup_reverse_array
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

It prints one `PASS` or `FAIL` line per check. Edit `exercise.c` until every line says
`PASS`. `-fsanitize=address,undefined` makes out-of-bounds accesses and other undefined
behaviour stop the program with a report that names the line, instead of silently giving
wrong answers.

Every folder you work in has a `README.md` with the exact commands for its files, and every
file has its own command in the comment at the top. C++ files use
`g++ -std=c++20` instead. The FreeRTOS topics need the kernel built once with
`tools/fetch_freertos.sh` (see
[04_concurrency_and_rtos/freertos](04_concurrency_and_rtos/freertos/README.md)).

## How to study

1. Open a topic's `README.md`. It gives the study order and the commands.
2. Read its `lesson.md`: why it matters, the mental model, core concepts, pitfalls,
   MISRA/CERT lens, interview questions.
3. Run its examples (in `examples/`). Read each program first, guess what it prints, then
   run it. Most end with an "Expected output" comment to compare against.
4. Work the exercises **in order**: warm-up, then core, then interview. Write your code where
   `exercise.c` says `YOUR CODE`, with autocomplete off. The hints at the bottom of the file
   are a ladder: read one at a time, only when stuck.
5. Compare with `solution.c` *after* every check passes. Then try the follow-up questions out
   loud.
6. Tick the topic in the module README when you can do its interview exercises from a blank
   file.

Exercise types: **write code**, **find the bug** (a buggy function to fix), **predict the
output** (write your guess next to each line before running it), **quiz** (answers checked
without giving them away) and **gdb hunts** (investigate a program in the debugger).
Concurrency topics also show how to rerun an exercise under ThreadSanitizer.

## Roadmap

`[CORE]` topics are the most frequently examined in embedded C/C++ interviews. Every one maps
to a lesson section and an interview-level exercise. They're all indexed, with short answers,
in [11_interview_prep/core_topics](11_interview_prep/core_topics/README.md), alongside a
[45-minute mock interview](11_interview_prep/core_topics/mock_interview.md).

| # | Module | Status |
|---|---|---|
| 00 | [Toolchain and debugging](00_toolchain_and_debugging/README.md): pipeline, `nm`/`objdump`/ELF, warnings, GDB, sanitizers and Valgrind, reading assembly, CMake | done |
| 01 | [C foundations](01_c_foundations/README.md): types, operators, pointers, strings, `const`/`volatile`, structs, function pointers, linkage, preprocessor, UB | done |
| 02 | [Embedded C](02_embedded_c/README.md): bit tricks, endianness, MMIO, interrupts, peripherals, fixed point, watchdogs, boot, CRC and CAN, HAL design | done |
| 03 | [Memory deep dive](03_memory_deep_dive/README.md): sections, stack frames, alignment, `memcpy`, aliasing, allocators, pools, caches, barriers, memory bugs, C++ ownership | done |
| 04 | [Concurrency and RTOS](04_concurrency_and_rtos/README.md): threads, atomics, lock-free queues, sync primitives, FreeRTOS, scheduling analysis, CPU-accelerator hand-offs | done |
| 05 | C++ foundations: RAII, move semantics, `static` members, templates basics | planned |
| 06 | Modern C++ and OOP: vtables, templates in depth, type erasure, constexpr | planned |
| 07 | Performance and accelerators: profiling, SIMD, VLIW, DMA tiling, vision kernels | planned |
| 08 | C++ for robotics: Eigen, transforms, control, estimation, ROS 2 | planned |
| 09 | System architecture and design: layering, state machines, case studies | planned |
| 10 | Standards and safety: MISRA, CERT, AUTOSAR, ISO 26262 / DO-178C, static analysis | planned |
| 11 | [Interview prep](11_interview_prep/README.md): core topics, mock interview, classic problems, DSA under constraints | core topics + mock interview done |
| -- | Capstones: RTOS sensor pipeline, simulated vision DSP, ROS 2 real-time node | planned |

## Repository layout

```
NN_module/README.md                     overview and topic list
NN_module/NN_topic/
    README.md                           start here: study order and commands
    lesson.md                           the tutorial
    examples/                           one program per file (demo_ub_* = deliberate UB)
    exercises/NN_<level>_<name>/        exercise.c (yours) and solution.c
04_concurrency_and_rtos/freertos/       FreeRTOSConfig.h and hooks for the RTOS topics
tools/                                  maintainer checks (check_all.sh runs them all),
                                        fetch_freertos.sh
```

Contribution conventions are in [CLAUDE.md](CLAUDE.md).

## Licence and references

The lessons are original writing. Books and standards are cited as further reading at the end
of each lesson. MISRA and AUTOSAR guidelines are described by intent only, never quoted.
