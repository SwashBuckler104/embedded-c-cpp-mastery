# Exercises: operators, precedence traps and sequencing

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Operator precedence](01_warmup_predict_precedence/exercise.c) |
| 02 | warm-up | quiz | [defined, unspecified or undefined?](02_warmup_defined_or_undefined_quiz/exercise.c) |
| 03 | core | write code | [Comparisons as values: sign, abs, clamp, count](03_core_comparisons_as_values/exercise.c) |
| 04 | core | find the bug | [The frame that is always two bytes long](04_core_find_bug_ternary_precedence/exercise.c) |
| 05 | core | find the bug | [The error counters that don't count](05_core_find_bug_short_circuit_counters/exercise.c) |
| 06 | core | write code | [A cursor-based binary parser](06_core_cursor_parser/exercise.c) |
| 07 | interview | predict the output | [Side effects and short-circuiting](07_interview_predict_side_effects/exercise.c) |
| 08 | interview | write code | [Integer division and modulo done right](08_interview_division_and_modulo/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_precedence
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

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
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
