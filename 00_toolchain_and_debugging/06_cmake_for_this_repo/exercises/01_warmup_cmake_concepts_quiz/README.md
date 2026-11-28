# 01 · Warm-up · Quiz: CMake building blocks

**Type:** quiz · **Time:** 10 min

Match each CMake construct to what it does.

| # | Construct |
|---|---|
| 1 | `target_include_directories(lib PRIVATE inc)` |
| 2 | `target_include_directories(lib PUBLIC inc)` |
| 3 | `target_include_directories(lib INTERFACE inc)` |
| 4 | `add_library(lib STATIC a.c b.c)` |
| 5 | `target_link_libraries(app PRIVATE lib)` |
| 6 | `$<$<CONFIG:Debug>:TRACE=1>` |
| 7 | `option(WITH_GPS "..." ON)` |
| 8 | `-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake` |
| 9 | `FetchContent_Declare(...)` + `FetchContent_MakeAvailable(...)` |
| 10 | `enable_testing()` + `add_test(NAME t COMMAND t)` |
| 11 | `file(GLOB ... CONFIGURE_DEPENDS ...)` |
| 12 | `CMakePresets.json` |

Effects:

- **a**: links `app` against `lib` and gives it `lib`'s PUBLIC and INTERFACE usage requirements
- **b**: named, shareable configure, build and test settings (`cmake --preset asan-ubsan`)
- **c**: the setting applies to the library's sources and to everything that links it
- **d**: registers a test that `ctest` can run, filter and label
- **e**: the setting applies to the library's own sources only
- **f**: a cached boolean the user can switch at configure time (`-DWITH_GPS=OFF`)
- **g**: lists files matching a pattern, and re-checks the list on every build
- **h**: a value decided per configuration when the build system is generated
- **i**: builds an archive of object files to be linked into other targets
- **j**: downloads (or finds) a dependency at configure time and adds its targets to the build
- **k**: the setting applies only to what links the library (typical for header-only libraries)
- **l**: selects the cross compiler, target flags and sysroot before the project's languages are enabled

Write one line per construct in [`answer.txt`](answer.txt), formatted like `1 a`.

<details><summary>Hint 1</summary>

PRIVATE is "for me", INTERFACE is "for my users", PUBLIC is "for both".
</details>
<details><summary>Hint 2</summary>

A toolchain file must be given on the *first* configure of a build tree: compiler detection happens
once.
</details>
<details><summary>Hint 3</summary>

This repository uses `file(GLOB ... CONFIGURE_DEPENDS)` to discover lessons and exercises, and
FetchContent (behind options) for FreeRTOS.
</details>
