# Java Concurrency → Embedded Equivalents

| Java | Bare metal | RTOS (FreeRTOS) | Host C++ (used in examples) |
|------|-----------|-----------------|-----------------------------|
| `new Thread(r).start()` | ISR / superloop task | `xTaskCreate` | `std::thread` |
| `thread.join()` | — | task notification / event group | `t.join()` |
| Thread priority | NVIC interrupt priority | task priority | — |
| Daemon thread | — | idle hook / low-priority task | `detach()` (avoid) |
| `synchronized` method/block | disable IRQs (RAII) | `xSemaphoreTake(mutex)` | `std::lock_guard<std::mutex>` |
| `wait()` / `notifyAll()` | flag + poll in superloop | `ulTaskNotifyTake` / queue receive | `std::condition_variable` |
| `BlockingQueue` (producer-consumer) | SPSC ring buffer | `xQueueSend` / `xQueueReceive` | `SpscQueue` (`_3`) |
| `ExecutorService` / thread pool | cooperative scheduler (`_5`) | fixed set of tasks | — |
| `ScheduledExecutorService` | SysTick + scheduler | software timers (`xTimerCreate`) | `_5` |
| `Future` / `CompletableFuture` | callback on completion / DMA done flag | task notification | `std::future` (heap — avoid) |
| `Semaphore` | counter + IRQ lock | counting semaphore | `std::counting_semaphore` |
| `CountDownLatch` | counter + flag | event group bits | `std::latch` |
| `AtomicInteger` | `std::atomic<int32_t>` | same | same |
| `ConcurrentHashMap` | avoid; single owner + messages | avoid; queues between tasks | — |
| `volatile` (Java) | `std::atomic` (C++ `volatile` is **weaker**!) | same | same |
| Virtual threads | coroutines / protothreads / state machines | — | C++20 coroutines |

## Big differences from Java

- **No blocking in ISRs.** The Java producer can `wait()`. An ISR must return quickly, so
  when the queue is full it drops the item and counts an overrun.
- **Determinism matters more than throughput.** A late motor-control update is a bug even if
  the average is fast.
- **Ownership is preferred over sharing.** Instead of many tasks locking one structure, give
  it to one task and send that task messages.
- **Priority inversion** is real: a low-priority task holding a mutex can block a high-priority
  one while a medium task runs. RTOS mutexes use priority inheritance; binary semaphores
  don't, so use a mutex for mutual exclusion.
- **Java `volatile` ≠ C++ `volatile`.** Java's gives visibility and ordering (like C++ seq_cst
  atomics for loads/stores). C++'s gives neither between threads.
