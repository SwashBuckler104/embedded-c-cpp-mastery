# Exercises: bit manipulation

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Set, clear, toggle, test](01_warmup_set_clear_toggle/exercise.c) |
| 02 | warm-up | write code | [Read and write a register field](02_warmup_field_read_write/exercise.c) |
| 03 | core | write code | [Align up, align down](03_core_align_up_down/exercise.c) |
| 04 | core | write code | [Count set bits and compute parity](04_core_popcount_parity/exercise.c) |
| 05 | core | write code | [Lowest bit, highest bit, next power of two](05_core_lowest_highest_bit/exercise.c) |
| 06 | core | write code | [Reverse the bits of a word](06_core_reverse_bits/exercise.c) |
| 07 | core | find the bug | [Status flags above bit 30](07_core_find_bug_flag_macros/exercise.c) |
| 08 | interview | write code | [The bit-trick round](08_interview_bit_tricks_bundle/exercise.c) |
| 09 | interview | write code | [Read and write bit fields across byte boundaries](09_interview_bitstream_reader/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_set_clear_toggle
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
