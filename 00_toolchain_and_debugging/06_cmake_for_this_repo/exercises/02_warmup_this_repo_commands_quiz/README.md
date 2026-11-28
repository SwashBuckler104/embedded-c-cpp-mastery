# 02 · Warm-up · Quiz: driving this repository's build

**Type:** quiz · **Time:** 5-10 min

Match each task with the command that does it in this repository.

| # | Task |
|---|---|
| 1 | run all of *your* exercise attempts with AddressSanitizer and UBSan |
| 2 | run the concurrency solutions and examples under ThreadSanitizer |
| 3 | build the bare-metal Cortex-M4 targets |
| 4 | build the lessons that need FreeRTOS |
| 5 | run just one exercise, by part of its name |
| 6 | show a failing test's own output |
| 7 | do locally everything CI does before you commit |
| 8 | check for forbidden words, em dashes and broken links |
| 9 | produce the hashes for a new quiz's answer key |
| 10 | list the tests a preset knows about, without running them |

Commands:

- **a**: `tools/check_repo.sh`
- **b**: `tools/hash_answers.py solution.txt`
- **c**: `--output-on-failure` (added to any `ctest` command)
- **d**: `WITH_FREERTOS=1 tools/check_all.sh`
- **e**: `cmake --preset freertos && cmake --build --preset freertos`
- **f**: `cmake --preset arm-cross && cmake --build --preset arm-cross`
- **g**: `ctest --preset debug -N`
- **h**: `ctest --preset asan-ubsan -L exercise`
- **i**: `ctest --preset tsan -L tsan`
- **j**: `ctest --preset debug -R memmove`

Write one line per task in [`answer.txt`](answer.txt), formatted like `1 a`. Then actually run
numbers 10 and 1.

<details><summary>Hint 1</summary>

`-L` filters by label (`example`, `exercise`, `solution`, `demo_ub`, `tsan`, `m00` to `m11`). `-R`
filters by a regular expression on the test name.
</details>
<details><summary>Hint 2</summary>

The presets are defined in `CMakePresets.json`. Each configure preset has a build directory under
`build/<name>`.
</details>
<details><summary>Hint 3</summary>

`tools/check_all.sh` runs GCC and Clang through debug, ASan+UBSan and TSan, plus FreeRTOS when asked.
</details>
