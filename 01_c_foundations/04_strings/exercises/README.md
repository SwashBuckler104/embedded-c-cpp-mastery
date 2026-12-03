# Exercises: strings

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [strings, sizes and lengths](01_warmup_predict_string_sizes/exercise.c) |
| 02 | warm-up | write code | [Reverse a string in place](02_warmup_reverse_in_place/exercise.c) |
| 03 | core | write code | [A bounded string builder for log lines](03_core_string_builder/exercise.c) |
| 04 | core | find the bug | [The status line that overflows its buffer](04_core_find_bug_log_line_overflow/exercise.c) |
| 05 | core | write code | [Split a sentence into fields, in place](05_core_split_fields/exercise.c) |
| 06 | core | write code | [Validate an NMEA sentence checksum](06_core_nmea_checksum/exercise.c) |
| 07 | interview | write code | [Integer to string (itoa) without the library](07_interview_int_to_string/exercise.c) |
| 08 | interview | write code | [Parse a `key = value` configuration line in place](08_interview_parse_key_value/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_string_sizes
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
