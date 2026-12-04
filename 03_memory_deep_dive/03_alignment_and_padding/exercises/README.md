# Exercises: alignment and padding

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [struct sizes](01_warmup_predict_struct_sizes/exercise.c) |
| 02 | warm-up | write code | [Reorder a struct to remove padding](02_warmup_reorder_struct/exercise.c) |
| 03 | core | write code | [`container_of`: from an embedded node back to its owner](03_core_container_of/exercise.c) |
| 04 | core | find the bug | [The DMA engine that rejects our buffers](04_core_find_bug_dma_alignment/exercise.c) |
| 05 | core | write code | [Compute a struct's layout like the compiler does](05_core_struct_layout_calculator/exercise.c) |
| 06 | interview | write code | [`aligned_malloc` and `aligned_free` on top of `malloc`](06_interview_aligned_malloc/exercise.c) |
| 07 | interview | predict the output | [unions, flexible arrays, _Alignas](07_interview_predict_layout_hard/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_struct_sizes
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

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
