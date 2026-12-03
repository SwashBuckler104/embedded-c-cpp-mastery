# Exercises: memory-mapped I/O

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [The right access for each register type](01_warmup_register_types_quiz/exercise.c) |
| 02 | warm-up | write code | [Write a register map from a datasheet table](02_warmup_register_map_struct/exercise.c) |
| 03 | core | write code | [A GPIO driver that never read-modify-writes the output register](03_core_gpio_bsrr_driver/exercise.c) |
| 04 | core | find the bug | [The mode that can only ever go up](04_core_find_bug_field_not_cleared/exercise.c) |
| 05 | core | write code | [Bit-band alias addresses](05_core_bitband_alias/exercise.c) |
| 06 | core | write code | [Read a status register exactly once](06_core_read_status_once/exercise.c) |
| 07 | interview | write code | [Write a polled SPI driver from its register description](07_interview_spi_register_driver/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_register_types_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
