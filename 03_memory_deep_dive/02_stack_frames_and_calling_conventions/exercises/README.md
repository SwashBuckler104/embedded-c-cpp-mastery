# Exercises: stack frames and calling conventions

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Calling conventions in numbers](01_warmup_abi_quiz/exercise.c) |
| 02 | warm-up | write code | [Variadic functions: `va_list`, promotions and `va_copy`](02_warmup_variadic_functions/exercise.c) |
| 03 | core | write code | [Worst-case stack depth from `-fstack-usage` and a call graph](03_core_worst_case_stack/exercise.c) |
| 04 | core | write code | [An MPU guard region below a stack](04_core_mpu_stack_guard/exercise.c) |
| 05 | core | write code | [Decode a Cortex-M fault: the stacked frame and the CFSR](05_core_fault_frame_decode/exercise.c) |
| 06 | core | find the bug | [The flood fill that eats the stack](06_core_find_bug_recursive_flood_fill/exercise.c) |
| 07 | interview | write code | [A minimal `snprintf` for a small target](07_interview_mini_printf/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_abi_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
