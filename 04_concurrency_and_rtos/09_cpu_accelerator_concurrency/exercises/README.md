# Exercises: CPU-accelerator concurrency

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A one-job mailbox between the CPU and an accelerator](01_warmup_job_mailbox/exercise.c) |
| 02 | warm-up | quiz | [What goes where?](02_warmup_what_goes_where_quiz/exercise.c) |
| 03 | core | write code | [The CPU side of a descriptor ring](03_core_descriptor_ring/exercise.c) |
| 04 | core | write code | [Ping-pong buffers with a DMA that never waits](04_core_ping_pong_overrun/exercise.c) |
| 05 | core | find the bug | [The accelerator that processes the wrong frame](05_core_find_bug_buffer_reuse/exercise.c) |
| 06 | core | write code | [A timeline fence that survives wraparound](06_core_timeline_fence/exercise.c) |
| 07 | interview | write code | [Zero-copy buffer ownership for a camera pipeline](07_interview_zero_copy_ownership/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_job_mailbox
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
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
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
```
