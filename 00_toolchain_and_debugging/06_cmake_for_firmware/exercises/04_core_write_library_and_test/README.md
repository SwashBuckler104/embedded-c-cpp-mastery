# 04 · Core · Write a CMakeLists.txt: library, application and test

**Type:** implement · **Time:** 20-30 min

The sources in [`project/`](project/) are a fixed-point low-pass filter library, a demo
application, and a test program. Write [`exercise/CMakeLists.txt`](exercise/CMakeLists.txt) in
modern, target-based CMake:

1. a static library `filter` from `src/filter.c`. Its users must get `include/` automatically.
2. an executable `filter_demo` from `app/main.c`, linked to `filter`.
3. testing enabled, and an executable `filter_test` from `tests/test_filter.c`, registered with
   CTest as a test called `filter_test` with the label `unit`.

The test configures and builds your project from scratch, runs `ctest -L unit` (exactly one test
must run and pass), and runs `filter_demo`.

## Constraints
- No `include_directories()`, `link_libraries()` or `CMAKE_C_FLAGS` edits: everything goes on
  targets.
- Don't list header files or use `file(GLOB)`; name the sources.

<details><summary>Hint 1</summary>

`add_library(filter STATIC ...)` and `target_include_directories(filter PUBLIC ...)`.
</details>
<details><summary>Hint 2</summary>

`enable_testing()` must come before `add_test()` in the top-level `CMakeLists.txt`, or `ctest` finds
nothing.
</details>
<details><summary>Hint 3</summary>

Labels are a test property: `set_tests_properties(filter_test PROPERTIES LABELS unit)`. This
repository uses the same mechanism for `example`, `exercise` and `solution`.
</details>
