# Exercises: lock-free queues

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercises 04 and 06): the task is in the comment at the top.
  Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A ring buffer with free-running indices](01_warmup_ring_buffer/exercise.c) |
| 02 | warm-up | write code | [An overwriting history buffer](02_warmup_ring_overwrite/exercise.c) |
| 03 | core | write code | [A lock-free SPSC queue: ISR to task](03_core_spsc_queue_c11/exercise.c) |
| 04 | core | write code | [A generic SPSC queue in C++](04_core_spsc_queue_cpp/exercise.cpp) |
| 05 | core | write code | [Zero-copy bulk access for DMA](05_core_spsc_bulk_dma/exercise.c) |
| 06 | interview | find the bug | [The SPSC queue that works on x86](06_interview_find_bug_spsc_ordering/exercise.cpp) |
| 07 | interview | write code | [A wait-free triple buffer (latest value wins)](07_interview_triple_buffer/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_ring_buffer
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 04 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise` |
| 06 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise` |

The ThreadSanitizer exercises are done when every line says `PASS` and ThreadSanitizer
prints no `WARNING`.

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

To run the reference solution, use the same command with `solution.c` (or
`solution.cpp`):

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
