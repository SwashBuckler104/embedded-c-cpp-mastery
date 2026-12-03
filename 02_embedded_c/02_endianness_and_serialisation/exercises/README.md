# Exercises: endianness and portable serialisation

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Detect the host's byte order at run time](01_warmup_detect_endianness/exercise.c) |
| 02 | warm-up | write code | [Byte swaps](02_warmup_byte_swap/exercise.c) |
| 03 | core | write code | [Endian-explicit load and store helpers](03_core_load_store_helpers/exercise.c) |
| 04 | core | write code | [Serialise an IMU packet to a fixed wire format](04_core_serialise_imu_packet/exercise.c) |
| 05 | core | find the bug | [Casting a byte buffer to a header struct](05_core_find_bug_header_cast/exercise.c) |
| 06 | interview | write code | [Write `htonl`/`ntohl` with no `#ifdef`](06_interview_portable_htonl/exercise.c) |
| 07 | interview | predict the output | [One word, three views](07_interview_predict_union_bytes/exercise.c) |
| 08 | interview | write code | [Decode CAN signals in Intel and Motorola byte order](08_interview_can_signal_decode/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_detect_endianness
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
