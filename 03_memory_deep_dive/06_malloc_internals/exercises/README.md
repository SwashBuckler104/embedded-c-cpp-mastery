# Exercises: `malloc` and `free` internals

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Pack and unpack block tags](01_warmup_block_tags/exercise.c) |
| 02 | warm-up | write code | [From request to block size](02_warmup_block_size/exercise.c) |
| 03 | core | write code | [An implicit-free-list allocator (first fit)](03_core_implicit_list_first_fit/exercise.c) |
| 04 | core | write code | [Immediate coalescing with boundary tags](04_core_coalescing/exercise.c) |
| 05 | core | write code | [Placement policy: first fit vs best fit](05_core_best_fit/exercise.c) |
| 06 | core | write code | [A heap consistency checker](06_core_heap_checker/exercise.c) |
| 07 | interview | write code | [Realloc that avoids copying when it can](07_interview_realloc/exercise.c) |
| 08 | interview | write code | [An explicit free list](08_interview_explicit_free_list/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_block_tags
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
