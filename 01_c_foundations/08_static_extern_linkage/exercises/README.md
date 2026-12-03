# Exercises: `static`, `extern`, linkage and translation units

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A message-ID generator](01_warmup_id_generator/exercise.c) |
| 02 | warm-up | predict the output | [static locals and shadowing](02_warmup_predict_static_locals/exercise.c) |
| 03 | core | write code (multi-file) | [Hide a module's state behind its interface](03_core_module_private_state/exercise/main.c) |
| 04 | core | find the bug (multi-file) | [The tick counter that never moves](04_core_find_bug_static_in_header/exercise/main.c) |
| 05 | core | find the bug | [Two calls, one static buffer](05_core_find_bug_static_buffer_return/exercise.c) |
| 06 | interview | write code | [Build a lookup table once, on first use](06_interview_lazy_crc_table/exercise.c) |
| 07 | interview | quiz | [Linkage and storage duration](07_interview_linkage_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_id_generator
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

**Predict-the-output exercises:** don't run them first. Write your guess next to each
line, then run and compare. `solution.c` explains every answer.

**Multi-file exercises** have an `exercise/` folder (you edit the files in it) and a
`solution/` folder, because the topic is how separate `.c` files are linked together.
Build all the `.c` files in the folder at once:

```sh
cd exercise
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined *.c -o exercise && ./exercise
```

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
