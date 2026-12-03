# Exercises: pointers and arrays

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE`. Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-20, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Reverse an array in place](01_warmup_reverse_array/exercise.c) |
| 02 | warm-up | predict the output | [What does sizeof print?](02_warmup_predict_sizeof/exercise.c) |
| 03 | core | write code | [Find the peak sample](03_core_find_max/exercise.c) |
| 04 | core | write code | [Row and column sums of a 2D array](04_core_matrix_row_sums/exercise.c) |
| 05 | core | write code | [De-interleave a DMA scan buffer](05_core_deinterleave/exercise.c) |
| 06 | core | find the bug | [The payload copy that only works sometimes](06_core_find_bug_payload_copy/exercise.c) |
| 07 | interview | write code | [Binary search with pointers](07_interview_lower_bound/exercise.c) |
| 08 | interview | predict the output | [Pointer arithmetic and bytes](08_interview_predict_pointer_arithmetic/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_reverse_array
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check:

```
PASS  even length {1,2,3,4}
FAIL  odd length {-5,0,7,9,11}
```

Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it shouldn't
have. The report names the line.

**Predict-the-output exercises:** don't run them first. Write your guess next to each line,
then run and compare. `solution.c` explains every answer.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
