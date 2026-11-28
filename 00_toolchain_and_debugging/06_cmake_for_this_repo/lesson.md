# CMake for this repository (and for firmware projects)

## 1. Why it matters

Every embedded team has a build system story, and most of the pain comes from the same few
mistakes: settings applied globally instead of per target, include paths that only work on one
machine, toolchains switched in an existing build tree, and variants hacked in with
`CMAKE_BUILD_TYPE` checks. Modern, target-based CMake fixes all of these. Knowing it also lets
you work fluently in this repository, which discovers hundreds of examples and exercises
automatically and runs them under several compilers and sanitizers.

## 2. Mental model

CMake runs in two phases. **Configure** reads `CMakeLists.txt` and builds a model of targets and
their properties. **Generate** writes a native build system (Makefiles, Ninja). Then the native
tool **builds**, and **CTest** runs registered tests.

```
 CMakeLists.txt ──configure──► targets + properties ──generate──► build.ninja / Makefile ──build──► binaries
      ▲                              │                                                       │
 CMakePresets.json            usage requirements flow                                   ctest runs
 (cache variables,            along target_link_libraries:                              add_test()s,
  toolchain, generator)
                              lib:  PRIVATE  -> only lib's own sources
                                    PUBLIC   -> lib's sources and everything linking lib
                                    INTERFACE-> only things linking lib
                              app ── target_link_libraries(app PRIVATE lib) ──► gets lib's PUBLIC+INTERFACE
```

A **target** (library or executable) owns its sources, include directories, compile definitions,
options, features and link dependencies. Settings travel with targets, so a consumer never repeats
a library's include path or macros (exercise 03).

## 3. Core concepts

### 3.1 A complete small project
[project_template/CMakeLists.txt](project_template/CMakeLists.txt) is a library, an application
and a labelled test in about 20 lines. [examples/build_project_template.c](examples/build_project_template.c)
drives a real, stand-alone build of it twice (option on and off), the same way you would by hand:

```sh
cmake -S project_template -B /tmp/tpl -DTELEMETRY_CRC=OFF
cmake --build /tmp/tpl
ctest --test-dir /tmp/tpl -L unit --output-on-failure
/tmp/tpl/telemetry_demo        # frame of 5 bytes: 42 03 01 02 03
```

Out-of-source build directories keep generated files away from the sources, and let you keep
several configurations side by side, as this repository's `build/<preset>` directories do.

### 3.2 Options, configurations and generator expressions
`option(TELEMETRY_CRC ... ON)` is a cached boolean a user flips with `-DTELEMETRY_CRC=OFF`. Use it to
choose sources or definitions (exercise 05). Per-configuration settings belong in generator
expressions, evaluated per configuration at generation time:

```cmake
target_compile_definitions(log PRIVATE $<$<CONFIG:Debug>:LOG_VERBOSE=1>)
target_compile_options(fw PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>)
```

The second line is how `cmake/EmbCourse.cmake` gives C++ files their extra flags. With multi-config
generators, `CMAKE_BUILD_TYPE` is empty, so `if(CMAKE_BUILD_TYPE ...)` silently does nothing.

### 3.3 Presets
`CMakePresets.json` names complete configurations, so nobody needs to remember flags:

| Preset | What it is |
|---|---|
| `debug`, `release` | GCC, no sanitizer |
| `asan-ubsan`, `tsan` | GCC with sanitizers; tests run under `setarch -R` |
| `clang-debug`, `clang-asan-ubsan`, `clang-tsan` | the same with Clang |
| `freertos`, `freertos-asan-ubsan` | also fetch FreeRTOS (POSIX port) and build the RTOS lessons |
| `arm-cross` | `arm-none-eabi-gcc` toolchain file, bare-metal targets only |

Each has matching build and test presets: `cmake --preset X`, `cmake --build --preset X`,
`ctest --preset X`.

A trap this course hit: if a build tree's compiler path changes, CMake deletes the cache and re-runs
*without the preset's cache variables*. Our clang-tsan tree silently became an unsanitized build that
way. `tools/check_all.sh` now verifies `EMB_SANITIZER` after configuring, and every configure prints
it.

### 3.4 How this repository builds itself
`CMakeLists.txt` includes `cmake/EmbCourse.cmake`, which:

1. globs `NN_module/NN_topic/{examples,exercises}/*` with `CONFIGURE_DEPENDS`, so a new topic is
   picked up on the next build;
2. creates `exm_...` targets for examples and `ex_...`/`sol_...` pairs for exercises (from
   `exercise.c`, an `exercise/` directory, or `answer.txt`), all sharing one `test.c`;
3. applies the strict warning set, C17/C++20, and the preset's sanitizer flags through
   `emb_apply_settings()`;
4. registers CTest tests with labels (`example`, `exercise`, `solution`, `demo_ub`, `tsan`, `m00`
   to `m11`);
5. reads markers in sources: `EMB-COMPILE-OPTIONS: -O2` adds flags to one target, and
   `EMB-EXPECT(asan-ubsan): <regex>` registers a `demo_ub_...` test that passes only if the
   sanitizer's report matches;
6. links FreeRTOS (`cmake/FreeRTOS.cmake`, `FetchContent` pinned to tag V11.2.0) only when
   `EMB_WITH_FREERTOS=ON`, and only into sources that include `FreeRTOS.h`.

Adding a topic is therefore just creating files in the right places. No CMake edits are needed.

### 3.5 Cross-compiling firmware
A toolchain file (`cmake/arm-none-eabi.cmake`) sets `CMAKE_SYSTEM_NAME Generic`, the cross compilers,
and the MCU flags for C, C++ *and* assembly (this course found and fixed a version that applied them
to C++ only). Firmware targets then add the linker script and map file:

```cmake
add_executable(fw startup_cm4.c main.c)
target_link_options(fw PRIVATE -T${CMAKE_CURRENT_SOURCE_DIR}/cortex_m4.ld -Wl,-Map=fw.map
                               -Wl,--gc-sections -Wl,--print-memory-usage)
add_custom_command(TARGET fw POST_BUILD COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:fw> fw.bin)
```

See [03 Memory: storage layout](../../03_memory_deep_dive/01_storage_layout/lesson.md) for the
linker script itself.

## 4. Pitfalls and UB

| Mistake | Consequence | Fix |
|---|---|---|
| `include_directories()`, `add_definitions()`, editing `CMAKE_C_FLAGS` | settings leak into every target, including third-party code | `target_*` commands with PRIVATE/PUBLIC/INTERFACE |
| a library's header needs an include path or macro marked PRIVATE | consumers fail to compile (exercise 03) | PUBLIC or INTERFACE |
| `if(CMAKE_BUILD_TYPE STREQUAL Debug)` | ignored by multi-config generators | `$<CONFIG:Debug>` |
| changing the toolchain or compiler on an existing build tree | cache wiped, preset variables lost, or the old compiler kept | a fresh build directory per toolchain |
| `file(GLOB src *.c)` without `CONFIGURE_DEPENDS` | new files ignored until someone re-runs cmake | list sources, or add `CONFIGURE_DEPENDS` |
| `FetchContent` on a branch | builds change underneath you | pin a tag or commit |
| `add_test()` without `enable_testing()` at the top level | `ctest` finds no tests | call `enable_testing()` first |
| in-source build | generated files mixed with sources, hard to clean | `-B build/...` |

## 5. MISRA / CERT lens

- Safety standards require a controlled, reproducible build: the exact compiler, version, flags and
  configuration recorded for every released image (part of configuration management in ISO 26262
  and DO-178C). Presets and pinned dependencies make the configuration explicit and reviewable.
- MISRA compliance claims are only valid for a stated build configuration, since behaviour can
  depend on implementation-defined choices (`-fshort-enums`, `char` signedness, optimisation).
  Treat the CMake files as part of the code that's reviewed.
- Warnings as errors, applied per target, keep third-party code (which you may not be allowed to
  modify) from blocking the build, while your own code stays strict.

## 6. Interview questions

1. What's the difference between PRIVATE, PUBLIC and INTERFACE in `target_*` commands?
   <details><summary>Answer</summary>

   PRIVATE applies to the target's own sources. INTERFACE applies only to targets that link it.
   PUBLIC is both. Through `target_link_libraries`, a consumer receives the PUBLIC and INTERFACE
   properties (its usage requirements), transitively along PUBLIC links. Header-only libraries
   are INTERFACE libraries.
   </details>
2. How do you set up CMake to cross-compile for a Cortex-M?
   <details><summary>Answer</summary>

   A toolchain file setting `CMAKE_SYSTEM_NAME Generic`, the `arm-none-eabi-` compilers, the MCU
   flags (`-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16`) for C, C++ and ASM, and
   `CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY` (no OS to link test programs against). Pass it on
   the first configure (or through a preset), add the linker script with `target_link_options`, and
   generate `.bin`/`.hex` with a post-build `objcopy`.
   </details>
3. Why are generator expressions needed? Give an example.
   <details><summary>Answer</summary>

   Some values are only known per configuration or per language at generation time, especially
   with multi-config generators. For example, `$<$<CONFIG:Debug>:TRACE=1>`, or
   `$<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>` for C++ files only, or `$<TARGET_FILE:fw>` for a target's
   output path.
   </details>
4. How would you build firmware variants (with/without a GPS driver, debug/release)?
   <details><summary>Answer</summary>

   Use `option()` or cache variables for features, selecting sources and PUBLIC definitions on the
   relevant targets. Use build types and generator expressions for debug/release differences, and
   presets to give each shipping variant a name. Each variant gets its own build directory, and CI
   builds all of them.
   </details>
5. How do you add a third-party library reproducibly?
   <details><summary>Answer</summary>

   Use `FetchContent` (or a git submodule, or a package manager) pinned to a tag or commit hash,
   ideally behind an option, and link its targets. Isolate it from your warning flags by applying
   warnings per target, not globally. This repository fetches FreeRTOS V11.2.0 only when
   `EMB_WITH_FREERTOS=ON`.
   </details>
6. How does CTest decide which tests to run, and how do you see a failing test's output?
   <details><summary>Answer</summary>

   Tests come from `add_test()` in the build tree (after `enable_testing()`). Filter with `-R regex`
   (names), `-L label`, `-E` to exclude, use `-j` for parallelism, and `--output-on-failure` to print
   a failing test's output. Test presets can bake these in.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [CMake building blocks](exercises/01_warmup_cmake_concepts_quiz/README.md) |
| 02 | warm-up | quiz | [Driving this repository's build](exercises/02_warmup_this_repo_commands_quiz/README.md) |
| 03 | core | find the bug | [The library its own users can't compile against](exercises/03_core_find_bug_private_include/README.md) |
| 04 | core | implement | [Write a CMakeLists.txt: library, application and test](exercises/04_core_write_library_and_test/README.md) |
| 05 | core | implement | [Build options and generator expressions](exercises/05_core_option_and_generator_expression/README.md) |
| 06 | interview | quiz | [Modern CMake](exercises/06_interview_modern_cmake_quiz/README.md) |

```sh
cmake --preset debug && cmake --build --preset debug
ctest --preset debug -L exercise -R cmake_for_this_repo --output-on-failure
```

## 8. Further reading

- Craig Scott, *Professional CMake: A Practical Guide* (self-published, updated regularly): the
  chapters on targets and usage requirements, generator expressions, presets, toolchains and testing.
- The official CMake documentation (free, cmake.org/cmake/help/latest): the `cmake-buildsystem(7)`
  manual on build specification and usage requirements, `cmake-generator-expressions(7)`,
  `cmake-presets(7)` and `cmake-toolchains(7)`.
- Daniel Pfeifer, "Effective CMake" (C++Now 2017), the talk that popularised target-based CMake.
- This repository: `CMakeLists.txt`, `cmake/EmbCourse.cmake`, `cmake/FreeRTOS.cmake`,
  `cmake/arm-none-eabi.cmake` and `CMakePresets.json` are all short and commented.
