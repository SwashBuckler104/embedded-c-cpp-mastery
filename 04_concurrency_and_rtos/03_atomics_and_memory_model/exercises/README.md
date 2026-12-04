# Exercises: atomics and the memory model

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercises 03 and 05): the task is in the comment at the top.
  Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Track a minimum and maximum with compare-and-swap](01_warmup_cas_min_max/exercise.c) |
| 02 | warm-up | write code | [A test-and-set spinlock](02_warmup_spinlock/exercise.c) |
| 03 | core | write code | [Publish a configuration by pointer (release/acquire)](03_core_publish_pointer/exercise.cpp) |
| 04 | core | write code | [A sequence lock for a pose estimate](04_core_seqlock/exercise.c) |
| 05 | core | write code | [Reference counting with the right memory orders](05_core_atomic_refcount/exercise.cpp) |
| 06 | interview | quiz | [Memory orders](06_interview_memory_order_quiz/exercise.c) |
| 07 | interview | write code | [A lock-free stack, and the ABA problem](07_interview_lock_free_stack_aba/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_cas_min_max
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 03 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise` |
| 05 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise` |

The ThreadSanitizer exercises are done when every line says `PASS` and ThreadSanitizer
prints no `WARNING`.

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

To run the reference solution, use the same command with `solution.c` (or
`solution.cpp`):

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
