# Exercises: threads, mutexes and condition variables

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercises 06 and 07): the task is in the comment at the top.
  Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Parallel maximum with pthreads](01_warmup_parallel_max/exercise.c) |
| 02 | warm-up | write code | [A mutex-protected statistics counter](02_warmup_locked_counter/exercise.c) |
| 03 | core | write code | [A bounded blocking queue with condition variables](03_core_bounded_blocking_queue/exercise.c) |
| 04 | core | find the bug | [Check-then-act](04_core_find_bug_check_then_act/exercise.c) |
| 05 | core | write code | [Transfers without deadlock: lock ordering](05_core_bank_transfer_lock_order/exercise.c) |
| 06 | interview | write code | [A thread-safe singleton in C++](06_interview_cpp_thread_safe_singleton/exercise.cpp) |
| 07 | interview | write code | [A generic blocking queue in C++](07_interview_cpp_blocking_queue/exercise.cpp) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_parallel_max
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 06 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise` |
| 07 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.cpp -o exercise && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

To run the reference solution, use the same command with `solution.c` (or
`solution.cpp`):

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
```
