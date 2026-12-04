# Exercises: why embedded avoids the heap

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercise 06): the task is in the comment at the
  top. Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A bump arena](01_warmup_bump_arena/exercise.c) |
| 02 | warm-up | write code | [A stack allocator with markers](02_warmup_stack_allocator/exercise.c) |
| 03 | core | write code | [A fixed-block pool with an in-place free list](03_core_fixed_block_pool/exercise.c) |
| 04 | core | write code | [A pool that catches double frees and foreign pointers](04_core_hardened_pool/exercise.c) |
| 05 | core | write code | [A slab allocator with size classes](05_core_slab_size_classes/exercise.c) |
| 06 | interview | write code | [A typed object pool in C++ (placement new)](06_interview_cpp_object_pool/exercise.cpp) |
| 07 | interview | write code | [A pool shared by an ISR and a task](07_interview_isr_safe_pool/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_bump_arena
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 06 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

To run the reference solution, use the same command with `solution.c` (or
`solution.cpp`):

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
