# FreeRTOS: tasks and scheduling

How an RTOS decides what runs: FreeRTOS tasks and their states, fixed-priority preemptive
scheduling, vTaskDelay versus vTaskDelayUntil, static task creation, wrap-safe tick
arithmetic, a cooperative scheduler, and rate-monotonic analysis.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).

## Set up FreeRTOS once

The examples and most exercises run on the real FreeRTOS kernel, built for Linux (the POSIX
port: each task is a host thread, and the kernel decides which one runs). Build it once,
from the repository root:

```sh
tools/fetch_freertos.sh
```

It downloads a pinned FreeRTOS-Kernel release and builds
`04_concurrency_and_rtos/freertos/build/libfreertos.a`. See
[../freertos/README.md](../freertos/README.md) for what it does and how a program uses it.

## Build and run any file

From `examples/`:

```sh
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include file.c ../../freertos/build/libfreertos.a -pthread -o file && ./file
```

From an exercise folder, one level deeper, with the sanitizers added. Then reading past the
end of an array, or other undefined behaviour, stops the program with a clear report:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
```

A few exercises are plain C without FreeRTOS; their command has no `-I` or library.

Every file also has its exact build command in the comment at the top.
