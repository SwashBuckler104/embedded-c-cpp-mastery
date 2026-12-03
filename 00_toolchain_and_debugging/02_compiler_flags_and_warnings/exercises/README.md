# Exercises: compiler flags and warnings as a teaching tool

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which warning flag catches it?](01_warmup_flag_for_snippet_quiz/exercise.c) |
| 02 | warm-up | quiz | [On by default, `-Wall`, `-Wextra`, or neither?](02_warmup_wall_or_wextra_quiz/exercise.c) |
| 03 | core | write code | [Conversion-clean sensor arithmetic](03_core_conversion_clean_arithmetic/exercise.c) |
| 04 | core | find the bug | [The casts that silenced the warnings](04_core_find_bug_casts_that_hide_bugs/exercise.c) |
| 05 | core | find the bug | [The overflow checks that vanish in release builds](05_core_find_bug_works_only_at_O0/exercise.c) |
| 06 | core | write code | [Parse compiler diagnostics for a CI warning report](06_core_parse_diagnostics/exercise.c) |
| 07 | interview | quiz | [What does each build flag do?](07_interview_build_flags_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_flag_for_snippet_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 05 | `gcc -std=c17 -Wall -Wextra -g -O2 -fsanitize=address,undefined exercise.c -o exercise && ./exercise` |

Exercise 05 is about code that breaks only when optimised, so it is built with `-O2`. Try it
with `-O0` as well and compare.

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
