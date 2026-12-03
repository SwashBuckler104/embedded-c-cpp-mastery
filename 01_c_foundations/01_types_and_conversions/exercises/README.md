# Exercises: types, integer sizes, promotion and conversions

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Integer promotion](01_warmup_predict_promotions/exercise.c) |
| 02 | warm-up | predict the output | [Predict the type of an expression](02_warmup_predict_expression_types/exercise.c) |
| 03 | core | write code | [Saturating addition without overflow](03_core_saturating_add/exercise.c) |
| 04 | core | write code | [Compute a buffer size without overflow](04_core_checked_buffer_size/exercise.c) |
| 05 | core | find the bug | [The length check that lets everything through](05_core_find_bug_frame_length/exercise.c) |
| 06 | core | find the bug | [The timeout that fails after 49.7 days](06_core_find_bug_tick_wraparound/exercise.c) |
| 07 | core | write code | [Convert a float to an integer safely](07_core_float_to_int_safely/exercise.c) |
| 08 | interview | write code | [Average two integers without overflow](08_interview_average_without_overflow/exercise.c) |
| 09 | interview | predict the output | [Signed meets unsigned](09_interview_predict_signed_unsigned/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_promotions
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 07 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Predict-the-output exercises:** don't run them first. Write your guess next to each
line, then run and compare. `solution.c` explains every answer.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
