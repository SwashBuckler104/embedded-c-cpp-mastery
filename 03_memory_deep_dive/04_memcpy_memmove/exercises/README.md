# Exercises: `memcpy`, `memmove`, `memset` and the string functions

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [`memcpy`, one byte at a time](01_warmup_byte_memcpy/exercise.c) |
| 02 | warm-up | write code | [`memset`](02_warmup_memset/exercise.c) |
| 03 | core | write code | [`memmove`: overlap-safe copying](03_core_memmove/exercise.c) |
| 04 | core | write code | [A word-at-a-time `memcpy`](04_core_word_memcpy/exercise.c) |
| 05 | core | write code | [`strlen`, `strcpy`, `strlcpy`](05_core_string_functions/exercise.c) |
| 06 | core | find the bug | [`memcmp` that sorts 0x80 before 0x01](06_core_find_bug_memcmp_sign/exercise.c) |
| 07 | interview | write code | [A word-at-a-time `memmove`](07_interview_word_memmove/exercise.c) |
| 08 | interview | find the bug | [`strncpy` is not a safe `strcpy`](08_interview_find_bug_strncpy/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_byte_memcpy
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
