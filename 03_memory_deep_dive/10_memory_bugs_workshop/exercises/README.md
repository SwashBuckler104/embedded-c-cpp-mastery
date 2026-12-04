# Exercises: memory bugs workshop

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [The half-cleared configuration](01_warmup_half_cleared_config/exercise.c) |
| 02 | warm-up | quiz | [Name the bug from its symptom](02_warmup_symptom_quiz/exercise.c) |
| 03 | core | find the bug | [The log that loses its lines](03_core_find_bug_stale_pointer_after_realloc/exercise.c) |
| 04 | core | find the bug | [The IMU log that tramples the heap](04_core_find_bug_truncated_size/exercise.c) |
| 05 | core | find the bug | [The command that changes while you read it](05_core_find_bug_slot_released_early/exercise.c) |
| 06 | core | find the bug | [One byte too far](06_core_find_bug_hex_off_by_one/exercise.c) |
| 07 | core | find the bug | [Who frees the packet?](07_core_find_bug_ownership/exercise.c) |
| 08 | interview | quiz | [Code review: find every memory bug](08_interview_code_review/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_half_cleared_config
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
