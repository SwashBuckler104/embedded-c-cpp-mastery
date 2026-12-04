# Exercises: FreeRTOS queues, semaphores, mutexes and notifications

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [A two-stage queue pipeline](01_warmup_queue_pipeline/exercise.c) |
| 02 | warm-up | write code | [Signal a task from an "ISR" with a binary semaphore](02_warmup_binary_semaphore_signal/exercise.c) |
| 03 | core | write code | [Protect a shared log with a mutex](03_core_mutex_shared_log/exercise.c) |
| 04 | core | find the bug | [The high-priority task that waits for everyone](04_core_find_bug_priority_inversion/exercise.c) |
| 05 | core | write code | [Count every event with task notifications](05_core_task_notification_counting/exercise.c) |
| 06 | interview | write code | [Wait for subsystems with an event group](06_interview_event_group_startup/exercise.c) |
| 07 | interview | write code | [An ISR-to-task pipeline that never blocks the ISR](07_interview_isr_to_task_pipeline/exercise.c) |

## Build and run

These programs run on the FreeRTOS kernel. Build it once with `tools/fetch_freertos.sh`
from the repository root (see [../../freertos/README.md](../../freertos/README.md)).

Go into the exercise folder, then:

```sh
cd 01_warmup_queue_pipeline
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
```
