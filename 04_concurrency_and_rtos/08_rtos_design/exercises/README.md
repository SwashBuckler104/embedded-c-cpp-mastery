# Exercises: RTOS design

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Hyperperiod, utilisation and the Liu & Layland test](01_warmup_hyperperiod_utilisation/exercise.c) |
| 02 | warm-up | predict the output | [Predict the schedule](02_warmup_predict_schedule/exercise.c) |
| 03 | core | write code | [Response-time analysis with ISRs, context switches, blocking](03_core_rta_isrs_blocking_jitter/exercise.c) |
| 04 | core | write code | [Blocking terms: priority ceiling versus priority inheritance](04_core_blocking_terms/exercise.c) |
| 05 | core | write code | [Simulate it: EDF versus fixed priority](05_core_edf_vs_fixed_priority/exercise.c) |
| 06 | core | find the bug | [The receive path that drops bytes under load](06_core_find_bug_deferred_handoff/exercise.c) |
| 07 | interview | quiz | [Real-time design](07_interview_rtos_design_quiz/exercise.c) |
| 08 | interview | write code | [How much CPU can the new feature have?](08_interview_wcet_budget/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_hyperperiod_utilisation
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 02 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

**Predict-the-output exercises:** don't run them first. Write your guess next to each
line, then run and compare. `solution.c` explains every answer.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
```
