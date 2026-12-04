# Exercises: semaphores, barriers, read-write locks and spinlocks

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercise 07): the task is in the comment at the top.
  Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A counting semaphore from a mutex and a condition variable](01_warmup_counting_semaphore/exercise.c) |
| 02 | warm-up | quiz | [Which primitive?](02_warmup_which_primitive_quiz/exercise.c) |
| 03 | core | write code | [A reusable (cyclic) barrier](03_core_cyclic_barrier/exercise.c) |
| 04 | core | write code | [Writers first: a read-write lock that doesn't starve writers](04_core_writer_preferring_rwlock/exercise.c) |
| 05 | core | find the bug | [The completion event that gets lost](05_core_find_bug_lost_event/exercise.c) |
| 06 | core | write code | [A fair spinlock: the ticket lock](06_core_ticket_lock/exercise.c) |
| 07 | interview | write code | [Parallel per-frame processing with `std::barrier`](07_interview_cpp_parallel_frames/exercise.cpp) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_counting_semaphore
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 07 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.cpp` has them, with the reasons.

To run the reference solution, use the same command with `solution.c` (or
`solution.cpp`):

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
```
