# Exercises: function pointers, callbacks and dispatch tables

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Pass, return and store function pointers](01_warmup_select_and_apply/exercise.c) |
| 02 | warm-up | write code | [Comparators for `qsort` and `bsearch`](02_warmup_qsort_comparators/exercise.c) |
| 03 | core | write code | [A static publish/subscribe event bus](03_core_event_bus/exercise.c) |
| 04 | core | write code | [A table-driven UART command shell](04_core_command_shell/exercise.c) |
| 05 | core | find the bug | [The callback whose context died](05_core_find_bug_dangling_callback_context/exercise.c) |
| 06 | core | write code | [A table-driven motor controller state machine](06_core_table_driven_fsm/exercise.c) |
| 07 | interview | quiz | [Read function pointer declarations](07_interview_declaration_quiz/exercise.c) |
| 08 | interview | write code | [A software timer service with callbacks](08_interview_software_timers/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_select_and_apply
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
