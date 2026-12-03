# Exercises: debouncing, watchdogs, state machines and the super-loop

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A counter debouncer with edge events](01_warmup_debounce_counter/exercise.c) |
| 02 | warm-up | quiz | [debouncing, watchdogs and super-loops](02_warmup_robustness_quiz/exercise.c) |
| 03 | core | write code | [Click, double-click and long-press from one button](03_core_button_gestures/exercise.c) |
| 04 | core | write code | [A watchdog supervisor for several tasks](04_core_watchdog_supervisor/exercise.c) |
| 05 | core | find the bug | [The watchdog that never bites](05_core_find_bug_watchdog_in_isr/exercise.c) |
| 06 | core | write code | [A time-triggered cooperative scheduler](06_core_time_triggered_scheduler/exercise.c) |
| 07 | interview | write code | [A byte-by-byte frame parser that resynchronises](07_interview_frame_parser/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_debounce_counter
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
