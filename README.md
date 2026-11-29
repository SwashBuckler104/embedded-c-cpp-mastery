# Embedded C/C++ Mastery

A structured practice course in **C and C++ for embedded, systems and robotics engineers**.
Every topic has a lesson that builds a mental model of what the machine actually does,
runnable self-checking examples, and practice exercises with automated tests. The goal is
blank-file fluency: writing correct low-level code without autocomplete. It's also good
preparation for embedded, systems and robotics interviews. Anyone is welcome to use it for
their own development.

- **C is C**: embedded C lessons are plain C17, not C++ written with a C accent.
- **Embedded-strict builds**: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
  -Werror`, and C++ adds `-fno-exceptions -fno-rtti`.
- **Every claim is checked by code**: examples and reference solutions pass on GCC and Clang
  under AddressSanitizer, UndefinedBehaviorSanitizer and (for concurrency) ThreadSanitizer.
  Deliberate-UB demos are tested to produce exactly the sanitizer report the lesson quotes.
- **Runs on a laptop**: registers, interrupts and DMA are simulated on the host. FreeRTOS runs
  on its POSIX port. A Cortex-M4 linker script and startup code build with the cross preset.

## Quick start

```sh
# Ubuntu 22.04/24.04: build-essential cmake (>= 3.21), optionally clang and gcc-arm-none-eabi
cmake --preset asan-ubsan
cmake --build --preset asan-ubsan -j

ctest --preset asan-ubsan -L solution            # reference solutions: all green
ctest --preset asan-ubsan -L exercise -R memcpy  # your attempts at one topic (red until solved)
```

| Preset | Purpose |
|---|---|
| `debug`, `release` | plain builds |
| `asan-ubsan` | the default for practice: memory errors and UB abort with a report |
| `tsan` | ThreadSanitizer for the concurrency module (`ctest --preset tsan -L tsan`) |
| `freertos`, `freertos-asan-ubsan` | also fetch FreeRTOS (POSIX port) and build the RTOS lessons |
| `clang-debug`, `clang-asan-ubsan`, `clang-tsan` | the same with Clang |
| `arm-cross` | bare-metal Cortex-M4 targets (needs `arm-none-eabi-gcc`) |

`tools/check_all.sh` builds and tests everything the way CI does.

> Sanitizer presets run tests under `setarch -R` (ASLR off for the test process). Linux 6.x
> kernels randomise mmap so strongly that TSan aborts, and ASan from LLVM < 18 crashes
> intermittently at start-up. Turning ASLR off for the test process avoids both and needs no
> root access.

## How to study

1. Read a topic's `lesson.md`: why it matters, mental model, core concepts, pitfalls,
   MISRA/CERT lens.
2. Run its examples (`ctest --preset asan-ubsan -L example -R <topic>`) and read their source.
3. Work the exercises **in order**: warm-up, then core, then interview. Edit `exercise.c` (or
   `answer.txt` for predict-the-output and quiz exercises) with autocomplete off, and run:
   ```sh
   ctest --preset asan-ubsan -L exercise -R <exercise-name> --output-on-failure
   ```
   Use the hint ladder in each README only when stuck, one hint at a time.
4. Compare with `solution.c` *after* your tests pass. Then try the interview follow-ups out
   loud.
5. Tick the topic in the module README when you can do its interview exercises from a blank
   file.

Exercise types: **implement**, **find the bug** (a buggy function plus a test; fix it),
**predict the output** (write the output, and the test runs the code to check), and **quiz**.
Concurrency exercises should also be run with `--preset tsan`.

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
CMakeLists.txt, CMakePresets.json   build, presets
cmake/                              course build helpers, FreeRTOS fetch, arm-none-eabi toolchain
common/test/                        minimal C/C++ test harness (TEST, CHECK, CHECK_EQ, ...)
common/include/emb/                 tiny shared helpers
common/freertos/                    FreeRTOSConfig.h and hooks shared by RTOS lessons
NN_module/NN_topic/
    lesson.md
    examples/                       self-checking demos (demo_ub_* = deliberate UB, sanitizer-verified)
    exercises/NN_<level>_<name>/    README.md, test.c, exercise.c (yours), solution.c
tools/                              check_all.sh, check_repo.sh, link checker, quiz hash helper
```

Contribution conventions are in [CLAUDE.md](CLAUDE.md).

## Licence and references

The lessons are original writing. Books and standards are cited as further reading at the end
of each lesson. MISRA and AUTOSAR guidelines are described by intent only, never quoted.
