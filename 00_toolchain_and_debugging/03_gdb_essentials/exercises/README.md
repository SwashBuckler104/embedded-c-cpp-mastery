# Exercises: GDB essentials

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which GDB command does it?](01_warmup_gdb_command_quiz/exercise.c) |
| 02 | warm-up | gdb hunt | [Inspect values the source doesn't show](02_warmup_inspect_values/exercise.c) |
| 03 | core | gdb hunt | [Watchpoint hunt: who corrupts the gain?](03_core_watchpoint_hunt/exercise.c) |
| 04 | core | gdb hunt | [Backtrace hunt: which sensor crashes the pipeline?](04_core_backtrace_hunt/exercise.c) |
| 05 | core | write code | [A hexdump line formatter](05_core_hexdump/exercise.c) |
| 06 | interview | write code | [Decode a Cortex-M HardFault](06_interview_decode_hardfault/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_gdb_command_quiz
gcc -std=c17 -Wall -Wextra -g -O0 exercise.c -o exercise && ./exercise
gdb ./exercise
```

In this topic every file is built with `-g -O0` and no sanitizer: `-g` adds the debug
information `gdb` needs, and `-O0` keeps every variable in memory so you can look at it.

**Write-code exercises** print one line per check, `PASS` or `FAIL`. Keep editing until
every line says `PASS`. When a check fails and you can't see why, debug your own code:
`break` on your function, `run`, then step through it.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

**gdb hunts:** the program to investigate is in the file, above `YOUR ANSWERS`. Build it
with the command at the top of the file (`-g -O0`, no sanitizer), run it under `gdb` to
find the answers, then write them into `answers[]` and run the program normally.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -O0 solution.c -o solution && ./solution
```
