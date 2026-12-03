# Exercises: protocols and integrity

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Three checksums: sum, XOR and Fletcher-16](01_warmup_checksums/exercise.c) |
| 02 | warm-up | predict the output | [Which check catches which error?](02_warmup_predict_detection/exercise.c) |
| 03 | core | write code | [A table-driven, streaming CRC-16](03_core_crc16_table/exercise.c) |
| 04 | core | write code | [COBS: framing with a fixed, tiny overhead](04_core_cobs/exercise.c) |
| 05 | core | write code | [Pack and unpack CAN signals (Intel and Motorola bit order)](05_core_can_signals/exercise.c) |
| 06 | core | find the bug | [The Modbus master that only talks to itself](06_core_find_bug_modbus_crc/exercise.c) |
| 07 | interview | write code | [CAN arbitration and acceptance filters](07_interview_can_arbitration/exercise.c) |
| 08 | interview | quiz | [Integrity checks, framing and CAN](08_interview_integrity_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_checksums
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

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
