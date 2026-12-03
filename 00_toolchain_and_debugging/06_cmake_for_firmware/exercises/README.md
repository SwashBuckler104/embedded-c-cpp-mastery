# Exercises: CMake for firmware projects

This topic has two kinds of exercise.

- **Quizzes** (01 and 05) are one C file each, like in every other topic: `exercise.c` (you
  fill in the answers) and `solution.c` (the answers, with reasons).
- **CMake projects** (02-04) are small real projects. Each folder has:
  - `project/`: the C sources (library, application, test). You don't change these.
  - `exercise/CMakeLists.txt`: the task is in the comment at the top. You edit this file.
  - `solution/CMakeLists.txt`: a reference answer. Try the exercise first.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [CMake building blocks](01_warmup_cmake_concepts_quiz/exercise.c) |
| 02 | core | find the bug | [The library its own users can't compile against](02_core_find_bug_private_include/exercise/CMakeLists.txt) |
| 03 | core | write CMake | [Library, application and test](03_core_write_library_and_test/exercise/CMakeLists.txt) |
| 04 | core | write CMake | [Build options and generator expressions](04_core_option_and_generator_expression/exercise/CMakeLists.txt) |
| 05 | interview | quiz | [Modern CMake](05_interview_modern_cmake_quiz/exercise.c) |

## Quizzes

```sh
cd 01_warmup_cmake_concepts_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

Fill in the `answers[]` array near the top of the file, then build and run. Each answer
prints `PASS` or `FAIL`. The checks compare a hash of your answer, so the file doesn't give
the answers away.

## CMake projects

You need CMake 3.16 or newer. Run the commands from the exercise's folder, for example:

```sh
cd 03_core_write_library_and_test
cmake -S exercise -B build/exercise && cmake --build build/exercise
ctest --test-dir build/exercise --output-on-failure
```

Each `exercise/CMakeLists.txt` lists its exact commands, including what to run to see that
it works. To try the reference answer, use `solution` instead of `exercise`:

```sh
cmake -S solution -B build/solution && cmake --build build/solution
```

If a configure step goes wrong after you edit the file, delete `build/` and run the
commands again.
