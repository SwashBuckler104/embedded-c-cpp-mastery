# Exercises: `const`, `volatile` and reading declarations

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [What does this const lock?](01_warmup_const_placement_quiz/exercise.c) |
| 02 | core | write code | [Poll a status register with a timeout](02_core_poll_with_timeout/exercise.c) |
| 03 | core | write code | [Drive a write-only register through a shadow copy](03_core_write_only_shadow/exercise.c) |
| 04 | core | find the bug | [The interrupt acknowledge that loses events](04_core_find_bug_irq_ack/exercise.c) |
| 05 | core | find the bug | [Casting away const](05_core_find_bug_const_cast/exercise.c) |
| 06 | interview | write code | [Write a polled UART driver from a register map](06_interview_uart_register_driver/exercise.c) |
| 07 | interview | gdb hunt | [Read these declarations](07_interview_declaration_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_const_placement_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

**gdb hunts:** the program to investigate is in the file, above `YOUR ANSWERS`. Build it
with the command at the top of the file (`-g -O0`, no sanitizer), run it under `gdb` to
find the answers, then write them into `answers[]` and run the program normally.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
