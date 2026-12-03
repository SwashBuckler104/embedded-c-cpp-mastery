# Exercises: sanitizers and Valgrind

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which tool catches it?](01_warmup_which_tool_quiz/exercise.c) |
| 02 | warm-up | quiz | [Read an AddressSanitizer report](02_warmup_read_asan_report/exercise.c) |
| 03 | core | find the bug | [Multi-frame reassembly that trusts the sender](03_core_find_bug_reassembly_overflow/exercise.c) |
| 04 | core | find the bug | [Freeing list nodes while walking the list](04_core_find_bug_free_while_iterating/exercise.c) |
| 05 | core | write code | [Make a fixed-block pool visible to the sanitizers](05_core_sanitizer_aware_pool/exercise.c) |
| 06 | core | find the bug | [The configuration loader that leaks on bad input](06_core_find_bug_leak_on_error_path/exercise.c) |
| 07 | interview | quiz | [Sanitizer and Valgrind trade-offs](07_interview_tool_tradeoffs_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_which_tool_quiz
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

In the find-the-bug exercises here, the starting code has the bug, so the first run stops
with a sanitizer report. That's expected: the report is your first clue. Read it top to
bottom (kind of error, the line that did it, where the memory came from) before changing
any code.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
