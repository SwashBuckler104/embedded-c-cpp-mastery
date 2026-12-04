# Exercises: FreeRTOS tasks and scheduling

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Timeouts that survive tick-counter wrap-around](01_warmup_wrap_safe_ticks/exercise.c) |
| 02 | warm-up | write code | [Create tasks with static memory](02_warmup_create_static_tasks/exercise.c) |
| 03 | core | write code | [A drift-free periodic task with deadline-miss detection](03_core_periodic_task/exercise.c) |
| 04 | core | write code | [A time-triggered cooperative scheduler](04_core_cooperative_scheduler/exercise.c) |
| 05 | core | predict the output | [Who runs when?](05_core_predict_preemption_order/exercise.c) |
| 06 | interview | write code | [Is this task set schedulable? Rate-monotonic analysis](06_interview_rate_monotonic_analysis/exercise.c) |

## Build and run

These programs run on the FreeRTOS kernel. Build it once with `tools/fetch_freertos.sh`
from the repository root (see [../../freertos/README.md](../../freertos/README.md)).

Go into the exercise folder, then:

```sh
cd 01_warmup_wrap_safe_ticks
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 01 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise` |
| 04 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise` |
| 06 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise -lm && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Predict-the-output exercises:** don't run them first. Write your guess next to each
line, then run and compare. `solution.c` explains every answer.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include solution.c ../../../freertos/build/libfreertos.a -pthread -o solution && ./solution
```
