# 04 · Concurrency and RTOS

Threads, interrupts and RTOS tasks sharing data correctly: races and how to see them
(ThreadSanitizer), locks and condition variables, `volatile` vs atomics, the memory model,
lock-free queues between ISRs and tasks, and FreeRTOS scheduling and IPC on its POSIX port.

**Prerequisites:** [01 C foundations](../01_c_foundations/README.md) (UB, `volatile`),
[03/07 pools](../03_memory_deep_dive/07_pools_and_arenas/lesson.md) (static allocation).

## Topics

`[CORE]` marks core interview topics.

- [ ] [01 Threads, mutexes and condition variables](01_threads_mutexes_condvars/README.md) `[CORE]`: races, critical sections, predicate loops, deadlock and lock ordering
- [ ] [02 `volatile` is not atomic](02_volatile_is_not_atomic/README.md) `[CORE]`: lost updates, ISR critical sections, 64-bit timer reads, BSRR
- [ ] [03 Atomics and the memory model](03_atomics_and_memory_model/README.md) `[CORE]`: orders, the store-buffering litmus test, CAS, seqlocks, refcounts, ABA
- [ ] [04 Lock-free queues](04_lock_free_queues/README.md) `[CORE]`: SPSC rings, zero-copy DMA regions, false sharing, triple buffers
- [ ] [05 Semaphores, barriers, read-write locks, spinlocks](05_sync_primitives/README.md): counting and signalling semaphores, latches and cyclic barriers, rwlock policies, ticket locks, why not to spin on one core
- [ ] [06 FreeRTOS: tasks and scheduling](06_freertos_tasks_and_scheduling/README.md) `[CORE]`: priorities, states, `vTaskDelayUntil`, static tasks, cooperative scheduling, rate-monotonic analysis
- [ ] [07 FreeRTOS: queues, semaphores, mutexes, priority inversion, notifications](07_freertos_sync_and_ipc/README.md) `[CORE]`: deferred interrupts, measured priority inversion, event groups
- [ ] [08 RTOS design](08_rtos_design/README.md): response-time analysis with ISRs, blocking and jitter, deadline-monotonic priorities, priority ceilings, EDF, deferred interrupts, WCET budgets
- [ ] [09 CPU-accelerator concurrency](09_cpu_accelerator_concurrency/README.md): mailboxes, descriptor rings and ownership bits, ping-pong DMA overruns, buffer ownership until the fence, wrap-safe timeline fences

## Working through a topic

Open the topic's `README.md`: it gives the study order (lesson, then examples, then
exercises) and the commands. Every example and exercise is one C or C++ file you build and
run with a single command. C uses the standard C11 `<threads.h>`, so no extra flag is needed:

```sh
cd 01_threads_mutexes_condvars/exercises/02_warmup_locked_counter
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

C++ files (in topics 01 to 05 and 09) use `g++ -std=c++20` instead. Exercises print a
`PASS` or `FAIL` line for each check. You're done when every line says `PASS`.

Data races are invisible to AddressSanitizer. ThreadSanitizer (`-fsanitize=thread`) reports
them, but on GCC 11 and Clang 14 it only works with C++ `std::thread`, not with C11
`<threads.h>`. So the race demos, and the exercises whose bug only ThreadSanitizer can show,
are C++ files; each topic's README gives the command.

Topics 06 and 07 run the real FreeRTOS kernel on Linux. Build it once with
`tools/fetch_freertos.sh`; [freertos/README.md](freertos/README.md) explains the set-up and
how it differs from a microcontroller.
