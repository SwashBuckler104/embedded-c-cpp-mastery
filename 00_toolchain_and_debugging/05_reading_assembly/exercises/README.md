# Exercises: reading generated assembly

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [What does each instruction do?](01_warmup_instruction_quiz/exercise.c) |
| 02 | warm-up | quiz | [Calling conventions on x86-64 and Cortex-M](02_warmup_calling_convention_quiz/exercise.c) |
| 03 | core | write code | [Write the C for an x86-64 listing](03_core_c_from_x86_listing/exercise.c) |
| 04 | core | write code | [Write the C for a Cortex-M4 listing](04_core_c_from_thumb_listing/exercise.c) |
| 05 | core | find the bug | [The loop that never sees the interrupt](05_core_find_bug_hoisted_poll/exercise.c) |
| 06 | interview | write code | [Divide by a constant without dividing](06_interview_divide_by_constant/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_instruction_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 05 | `gcc -std=c17 -Wall -Wextra -g -O2 -fsanitize=address,undefined exercise.c -o exercise && ./exercise` |

Exercise 05 is about what the optimiser does to a polling loop, so it is built with `-O2`.

To look at the assembly of your own answer, use the command from the exercise's header, for
example `gcc -O2 -S -fno-asynchronous-unwind-tables exercise.c -o -`.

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
