# Exercises: caches for the programmer

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Where does an address go in the cache?](01_warmup_address_split/exercise.c) |
| 02 | warm-up | predict the output | [Count the cache misses](02_warmup_predict_misses/exercise.c) |
| 03 | core | write code | [A cache-friendly matrix transpose](03_core_tiled_transpose/exercise.c) |
| 04 | core | write code | [Cache maintenance around DMA](04_core_dma_cache_maintenance/exercise.c) |
| 05 | core | find the bug | [Two cores, one cache line](05_core_find_bug_false_sharing/exercise.c) |
| 06 | interview | quiz | [Caches](06_interview_cache_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_address_split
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
