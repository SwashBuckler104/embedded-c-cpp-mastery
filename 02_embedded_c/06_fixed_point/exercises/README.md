# Exercises: fixed-point arithmetic

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Q-format values](01_warmup_predict_q_values/exercise.c) |
| 02 | warm-up | write code | [Convert between float and fixed point safely](02_warmup_conversions/exercise.c) |
| 03 | core | write code | [Q16.16 multiply and divide](03_core_q16_mul_div/exercise.c) |
| 04 | core | write code | [A fixed-point PI controller with anti-windup](04_core_pi_controller/exercise.c) |
| 05 | core | find the bug | [The filter that is half as loud](05_core_find_bug_q15_filter/exercise.c) |
| 06 | core | write code | [Sine and cosine from a quarter-wave table](06_core_sine_table/exercise.c) |
| 07 | interview | write code | [Integer square root, and a Q16.16 square root](07_interview_integer_sqrt/exercise.c) |
| 08 | interview | quiz | [Fixed point](08_interview_fixed_point_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_q_values
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 02 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise` |
| 06 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise` |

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
