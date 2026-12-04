# Exercises: undefined behaviour

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Overflow-checked addition and subtraction](01_warmup_checked_add/exercise.c) |
| 02 | warm-up | write code | [Shifts without undefined behaviour](02_warmup_safe_shifts/exercise.c) |
| 03 | core | find the bug | [Averaging two readings](03_core_find_bug_average/exercise.c) |
| 04 | core | find the bug | [The moving-average filter that eats its own index](04_core_find_bug_moving_average/exercise.c) |
| 05 | core | find the bug | [Freeing a linked list](05_core_find_bug_list_free/exercise.c) |
| 06 | interview | quiz | [defined, implementation-defined, unspecified or UB?](06_interview_ub_classification_quiz/exercise.c) |
| 07 | interview | write code | [A robust `atoi`: parse an int32 without overflow](07_interview_parse_i32/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_checked_add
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
