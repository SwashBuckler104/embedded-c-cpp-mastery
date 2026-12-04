# FreeRTOS on your PC

The topics [06](../06_freertos_tasks_and_scheduling/README.md) and
[07](../07_freertos_sync_and_ipc/README.md) run the real FreeRTOS kernel on Linux. It is
the same kernel code that runs on a microcontroller. Only the "port" underneath differs:
the small piece that switches tasks and makes the tick.

```
  your program (tasks, queues, semaphores)        same code as on the MCU
  ---------------------------------------
  FreeRTOS kernel: tasks.c, queue.c, ...          same code as on the MCU
  ---------------------------------------
  port: POSIX/Linux                               differs: on Cortex-M this is
    each task = one host thread, but the            PendSV, SysTick and a few
    kernel lets only one run at a time;             lines of assembly
    the tick = a 1 ms host timer
```

## Set it up once

From the repository root:

```sh
tools/fetch_freertos.sh
```

The script needs `git`, `gcc` and `ar`. It:

1. clones FreeRTOS-Kernel at a pinned release tag (V11.2.0) into `build/FreeRTOS-Kernel/`,
2. copies every header a program needs, with this folder's `FreeRTOSConfig.h`, into
   `build/include/`,
3. compiles the kernel, the POSIX port and `freertos_hooks.c` into `build/libfreertos.a`.

`build/` is ignored by git. Run the script again after you change `FreeRTOSConfig.h`,
because the kernel is compiled with it.

## Build a program with it

A FreeRTOS program needs two extra things on the command line: the header folder (`-I`)
and the library. From a topic's `examples/` folder:

```sh
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include file.c ../../freertos/build/libfreertos.a -pthread -o file && ./file
```

From an exercise folder, one level deeper, the paths start with `../../../`. Every file
has its exact command in the comment at the top.

## What is in this folder

| File | What it is |
|---|---|
| [FreeRTOSConfig.h](FreeRTOSConfig.h) | The kernel settings every lesson shares: 1 ms tick, 8 priorities, preemption with time slicing, static and dynamic allocation. Close to a typical Cortex-M project. |
| [freertos_hooks.c](freertos_hooks.c) | Functions the kernel expects the application to provide (memory for its idle and timer tasks, what to do when an assert fails), plus `host_end_scheduler()`. |

### `host_end_scheduler()`

On a microcontroller, `vTaskStartScheduler()` never returns: the tasks run until power
off. A lesson on a PC wants to stop after a while and print what happened. A task calls
`host_end_scheduler()`. The kernel stops, `vTaskStartScheduler()` returns in `main()`, and
`main()` prints the results. The calling task never continues. This is a course helper
for the PC only: it does not exist on a real target.

## Things that differ from a microcontroller

- **Stack sizes mean nothing here.** Each task really runs on a host thread with a normal
  Linux stack, so `configMINIMAL_STACK_SIZE` and stack high-water marks are not
  meaningful. On an MCU they are vital.
- **Interrupts are simulated.** The POSIX port has no interrupt controller. Lessons play
  an ISR with a high-priority task that calls the `...FromISR` functions, exactly as a
  handler would.
- **Timing is approximate.** The tick comes from a host timer. On a busy PC a task can
  start a tick late, which `vTaskDelay` loops then carry forward. Lessons that print tick
  counts are written so the result does not depend on this.
- **Sanitizers check your code, not the kernel.** The kernel is compiled without them,
  because the port switches tasks with signals, which the sanitizers do not model.
  AddressSanitizer and UBSan work on your own code. ThreadSanitizer is not used with
  FreeRTOS programs.
