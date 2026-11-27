# Embedded C/C++ Mastery

A structured repository to take **embedded C/C++ from basics to firmware-grade skills** —
rebuilt from my [`java-mastery-rohit`](https://github.com/rohit-kuna-notes/java-mastery-rohit)
notes. Same 13-module roadmap, re-targeted at microcontrollers: no heap, no exceptions,
no RTTI, real hardware patterns.

The code is modern C++ (C++20), and the patterns carry straight over to C firmware: fixed-width
types, bit manipulation, volatile registers, ring buffers, `void*` callbacks, pools, ISRs
and linker sections are the same ideas in both languages.

Every example **builds and runs on a normal PC** (registers and interrupts are simulated),
so you can learn without a board. Each example checks its own results, so `ctest` tells you
whether everything works.

## Quick start

```bash
cmake -B build                      # Debug build, C++20, -Werror -fno-exceptions -fno-rtti
cmake --build build -j
ctest --test-dir build              # 45 self-checking examples
./build/09_concurrency___3_spsc_lockfree_queue    # run any single example
```

Requirements: CMake ≥ 3.20 and GCC ≥ 12 or Clang ≥ 16 (C++20 with `<ranges>`, `<span>`, `<semaphore>`).

## How it's organized

Every module follows the same shape as the Java repo:

```
NN_module_name/
  README.md     # what the topic covers + an action-plan checklist (progress tracker)
  notes/        # markdown reference notes, numbered _1, _2, ...
  worksheet/    # practice copies of src/ with // TODO: markers
  src/          # reference implementations (the "answer key"), one runnable program per file
```

### Practising with worksheets

In `src/`, the parts you're meant to write yourself are marked:

```cpp
// >>> SOLUTION: hint for what to write
...reference code...
// <<< SOLUTION
```

`tools/gen_worksheets.py` turns each block into `// TODO: hint` under `worksheet/`.
Work in `worksheet/`, then:

```bash
cmake -B build -DBUILD_WORKSHEETS=ON
cmake --build build -- -k           # -k: keep building past files you haven't finished
ctest --test-dir build -R worksheet # a worksheet test passes once your code is right
```

In files that use `static_assert`, the compiler is your first test: the file won't compile
until those parts are right.

## Roadmap

| # | Module | Java origin | Status |
|---|--------|-------------|--------|
| 01 | [Basics](01_basics) — fixed-width types, bit manipulation, heap-free strings, `constexpr`/`volatile` | 01_basics | 4 examples |
| 02 | [OOP](02_oop) — virtual cost, overloading, CRTP, RAII guards | 02_oop | 4 examples |
| 03 | [Templates](03_templates) — generics → templates, concepts, compile-time CRC table | 03_generics | 3 examples |
| 04 | [Containers](04_containers) — `std::array`, ring buffer, static vector, fixed LRU, static map, heap | 04_collections | 5 examples |
| 05 | [Callables](05_callables) — function pointers, ISR vector table, lambdas, comparators, inplace function | 05_functional_interfaces | 4 examples |
| 06 | [Algorithms](06_algorithms) — Streams → `<algorithm>` & ranges, grouping without HashMap | 06_streams | 3 examples |
| 07 | [Error handling](07_error_handling) — no exceptions: `[[nodiscard]]`, `Result<T,E>`, asserts, watchdog | 07_exceptions | 3 examples |
| 08 | [Hardware I/O](08_hardware_io) — memory-mapped registers, type-safe fields, HAL + mocks | 08_io_java | 3 examples |
| 09 | [Concurrency](09_concurrency) — ISRs, atomics, critical sections, SPSC queue, scheduler, semaphores | 09_concurrency | 6 examples |
| 10 | [Memory & toolchain](10_memory_and_toolchain) — sections, boot, pools, alignment | 10_jvm_internals | 3 examples |
| 11 | [Modern C++](11_modern_cpp) — C++17/20 features that are free on MCUs | 11_modern_java | 2 examples |
| 12 | [Design patterns](12_design_patterns) — adapter, builder, singleton, state machine, observer | 12_design_patterns | 5 examples |
| 13 | [Comparisons](13_comparisons) — Java ↔ embedded C++ cheat sheets, interview Q&A | 13_comparisons | notes |

Unchecked items in each module's action plan are next steps to build out.

## The embedded rules this repo follows

- **No heap after startup** — fixed-capacity containers and pools (modules 04, 10)
- **No exceptions, no RTTI** — `-fno-exceptions -fno-rtti` on every file (module 07)
- **Warnings are errors** — `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror`
- **Compile-time over run-time** — `constexpr`, `consteval`, `static_assert` wherever possible
- **Testable on the host** — hardware behind interfaces, simulated registers and interrupts

## Going to real hardware

`cmake/arm-none-eabi.cmake` is a starter toolchain file for Cortex-M (GNU Arm toolchain).
The examples here use `printf` and, in module 09, `std::thread` to simulate interrupts, so
copy the *patterns* (ring buffer, register fields, pools, scheduler…) into a firmware project
with its own startup code and linker script — see `10_memory_and_toolchain/notes`.
Good next boards: STM32 Nucleo-F401RE, Raspberry Pi Pico (RP2040), nRF52840 DK.
