# 09 — Concurrency: Interrupts, Atomics, RTOS Patterns

The most important module for firmware. Java threads become **interrupts** (and RTOS tasks).
The examples simulate ISRs with `std::thread` on your PC, so you can see real races and fix them.

> Java origin: `09_concurrency` (createThread, joinThread, synchronization, interThreadCommunication, executorService, synchronizers)

## Action Plan
- [x] ISR vs main loop data race; why `volatile` is not enough; `std::atomic`, lock-free checks for Cortex-M0 (`src/_1_isr_shared_data_race.cpp`)
- [x] Critical sections: `lock_guard`, minimal lock scope, separate locks, `scoped_lock` deadlock avoidance (`src/_2_critical_sections_and_locks.cpp`)
- [x] Lock-free SPSC ring buffer — port of `ProducerConsumer.java` for ISR → main (`src/_3_spsc_lockfree_queue.cpp`)
- [x] Acquire/release ordering: DMA-complete flag handoff (`src/_4_memory_ordering_handoff.cpp`)
- [x] Cooperative time-triggered scheduler (superloop) — the "executor" of bare metal, wrap-safe ticks (`src/_5_cooperative_scheduler.cpp`)
- [x] Binary/counting semaphores and latch ↔ FreeRTOS primitives (`src/_6_semaphores_and_events.cpp`)
- [ ] FreeRTOS on the host (POSIX port): tasks, queues, priorities
- [ ] Priority inversion and priority inheritance mutexes
- [ ] Interrupt priorities and nesting on the Cortex-M NVIC; `BASEPRI` masking
- [ ] Measuring ISR latency and jitter with a GPIO + logic analyser

## Notes
- [`notes/_1_interrupts_and_atomics.md`](notes/_1_interrupts_and_atomics.md)
- [`notes/_2_java_threads_to_embedded.md`](notes/_2_java_threads_to_embedded.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
