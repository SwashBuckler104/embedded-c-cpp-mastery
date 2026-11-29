# 04 · Concurrency and RTOS

Threads, interrupts and RTOS tasks sharing data correctly: races and how to see them
(ThreadSanitizer), locks and condition variables, `volatile` vs atomics, the memory model,
lock-free queues between ISRs and tasks, and FreeRTOS scheduling and IPC on its POSIX port.

**Prerequisites:** [01 C foundations](../01_c_foundations/README.md) (UB, `volatile`),
[03/07 pools](../03_memory_deep_dive/07_pools_and_arenas/lesson.md) (static allocation).

Every example and solution in this module also runs under ThreadSanitizer:

```sh
cmake --preset tsan && cmake --build --preset tsan
ctest --preset tsan -L tsan                       # all examples + solutions under TSan
ctest --preset tsan -L exercise -R volatile_is    # your attempts
cmake --preset freertos && cmake --build --preset freertos   # adds the FreeRTOS lessons
```

## Topics

`[CORE]` marks core interview topics.

- [ ] [01 Threads, mutexes and condition variables](01_threads_mutexes_condvars/lesson.md) `[CORE]`: races, critical sections, predicate loops, deadlock and lock ordering
- [ ] [02 `volatile` is not atomic](02_volatile_is_not_atomic/lesson.md) `[CORE]`: lost updates, ISR critical sections, 64-bit timer reads, BSRR
- [ ] [03 Atomics and the memory model](03_atomics_and_memory_model/lesson.md) `[CORE]`: orders, the store-buffering litmus test, CAS, seqlocks, refcounts, ABA
- [ ] [04 Lock-free queues](04_lock_free_queues/lesson.md) `[CORE]`: SPSC rings, zero-copy DMA regions, false sharing, triple buffers
- [ ] [05 Semaphores, barriers, read-write locks, spinlocks](05_sync_primitives/lesson.md): counting and signalling semaphores, latches and cyclic barriers, rwlock policies, ticket locks, why not to spin on one core
- [ ] [06 FreeRTOS: tasks and scheduling](06_freertos_tasks_and_scheduling/lesson.md) `[CORE]`: priorities, states, `vTaskDelayUntil`, static tasks, cooperative scheduling, rate-monotonic analysis
- [ ] [07 FreeRTOS: queues, semaphores, mutexes, priority inversion, notifications](07_freertos_sync_and_ipc/lesson.md) `[CORE]`: deferred interrupts, measured priority inversion, event groups
- [ ] [08 RTOS design](08_rtos_design/lesson.md): response-time analysis with ISRs, blocking and jitter, deadline-monotonic priorities, priority ceilings, EDF, deferred interrupts, WCET budgets
- [ ] [09 CPU-accelerator concurrency](09_cpu_accelerator_concurrency/lesson.md): mailboxes, descriptor rings and ownership bits, ping-pong DMA overruns, buffer ownership until the fence, wrap-safe timeline fences
