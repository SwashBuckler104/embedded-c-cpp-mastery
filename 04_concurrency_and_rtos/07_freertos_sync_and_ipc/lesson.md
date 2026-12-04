# FreeRTOS: queues, semaphores, mutexes, priority inversion, notifications

## 1. Why it matters

Every RTOS design comes down to how tasks and interrupts hand each other data and wake each
other up. Picking the wrong primitive gives the classic field failures: a lost interrupt with a
binary semaphore, an unbounded priority inversion with a semaphore used as a lock, an ISR
that blocks, a task that waits forever because nothing has a timeout. Interviewers ask "mutex
vs semaphore", "what is priority inversion", and "how do you defer work from an ISR" more than
anything else about RTOSes.

## 2. Mental model

```
 primitive          carries data?  owner?  counts?      ISR may give/send?   typical use
 -----------------  -------------  ------  -----------  -------------------  ------------------------------
 queue              yes (copied)   no      depth N      yes (FromISR)        messages, samples, commands
 binary semaphore   no             no      saturates 1  yes (FromISR)        "something happened" signal
 counting semaphore no             no      up to max    yes (FromISR)        counting events, resource pools
 mutex              no             YES     0/1          NO                   mutual exclusion + inheritance
 recursive mutex    no             YES     nest depth   NO                   re-entrant locking
 task notification  32-bit value   no      yes          yes (FromISR)        wake ONE specific task, fast
 event group        bits           no      bits         via timer daemon     wait for any/all conditions
```

Deferred interrupt processing, the pattern behind most RTOS drivers:

```
  ISR (microseconds, can't block)              handler task (normal priority, may block)
  ack hardware, grab data                      for (;;) {
  xQueueSendFromISR / vTaskNotifyGiveFromISR       wait (queue receive / notify take, timeout)
  portYIELD_FROM_ISR(woken)  ---- wakes ---->      process: parse, filter, log, act
                                               }
```

Priority inversion, measured in [examples/priority_inversion.c](examples/priority_inversion.c)
(ticks counted from the moment L takes the lock):

```
 prio 3 H:  asks for the lock (t=0) ..... blocked ......................... gets it
 prio 2 M:  runs (t=0) ========= CPU hog until t=50 =========
 prio 1 L:  has the lock, preempted by M while H waits ................... releases
 binary semaphore: H waited 50 ticks     mutex (inheritance: L runs at prio 3): H waited 20
```

## 3. Core concepts

### 3.1 Queues
[examples/queue_producer_consumer.c](examples/queue_producer_consumer.c): items are **copied**
into queue storage (static here), so the sender can reuse its variable immediately. Send blocks
while full and receive blocks while empty, each with a timeout. A receive timeout doubles as a
liveness check ("no IMU data for 20 ms"). For large data, queue a pointer into a pool and define
who owns the buffer.

### 3.2 Semaphores: signalling
A binary semaphore is a one-bit "event happened" flag. It **saturates**: three gives before a
take leave one pending (exercise 02). When every event must be counted, use a counting
semaphore or a notification count (exercise 05).

### 3.3 Mutexes: exclusion with an owner
A mutex records which task holds it, which enables **priority inheritance**: while a
higher-priority task waits, the holder runs at that priority, so medium-priority tasks can't
starve it. That bounds the inversion to one critical section per lock. Holding a mutex across a
blocking call is allowed (unlike a critical section). Never use a mutex from an ISR. Always take
with a timeout in production code, so a stuck holder is detected rather than hanging the system.

[examples/priority_inversion.c](examples/priority_inversion.c) measures it: about 50 ticks with
a binary semaphore, about 20 with a mutex. Exercise 04 asks you to find and fix the same bug.

### 3.4 Critical sections vs scheduler suspension vs mutexes

| Mechanism | Blocks what | Can block inside? | Cost | Use for |
|---|---|---|---|---|
| `taskENTER_CRITICAL()` | interrupts up to `configMAX_SYSCALL_INTERRUPT_PRIORITY`, and switches | no | lowest, adds IRQ latency | a few instructions |
| `vTaskSuspendAll()` | task switches only (ISRs still run) | no | low | longer sections without ISR sharing |
| mutex | only tasks that want the same lock | yes | higher | longer or blocking sections |

### 3.5 Interrupt-safe APIs
Only `...FromISR` functions may be called from interrupts. They never block, report through
`pxHigherPriorityTaskWoken` whether a context switch is due, and are followed by
`portYIELD_FROM_ISR(woken)`. On Cortex-M, an ISR calling FreeRTOS APIs must have a priority
numerically **at or above** `configMAX_SYSCALL_INTERRUPT_PRIORITY` (that is, logically lower or
equal); misconfiguring this is a classic hard-to-debug crash. Interrupts above that level must
not call FreeRTOS at all. **Host model:** these lessons run the ISR body in the highest-priority
task, because the POSIX port has no real interrupts. The calls are exactly those an interrupt
handler would make.

### 3.6 Task notifications
Each task has a notification value that another task or an ISR can increment, set or OR into,
waking the task. It's faster and smaller than a semaphore, and it's ideal for "an ISR wakes its
driver task" (exercise 05, [examples/deferred_interrupt.c](examples/deferred_interrupt.c)).
Limits: one receiving task, and no queueing of data beyond the 32-bit value.

### 3.7 Event groups
Bits that tasks set and wait on, with any or all semantics plus a timeout. Use them for start-up
coordination ("IMU and barometer and GPS ready") and multi-condition waits (exercise 06).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| Binary semaphore used as a lock | unbounded priority inversion (no inheritance) |
| Mutex given from an ISR, or by a non-owner | undefined/asserted; inheritance is meaningless there |
| Non-FromISR API in an ISR | assertion or corrupted kernel state |
| ISR priority above `configMAX_SYSCALL_INTERRUPT_PRIORITY` calling FreeRTOS | random kernel corruption on Cortex-M |
| `portMAX_DELAY` everywhere | a fault becomes a silent hang, with no recovery or report |
| Blocking inside `taskENTER_CRITICAL` | deadlock or an assertion |
| Binary semaphore for bursty events | lost events (saturation) |
| ISR blocking or retrying on a full queue | missed interrupts, wrecked latency; drop and count instead |
| Queueing pointers to stack buffers | dangling data when the sender's frame is gone |

## 5. MISRA / CERT lens

- The FreeRTOS kernel API is used in MISRA projects with documented deviations (for example the
  pointer casts behind its handle types).
- Coding standards for safety systems commonly require timeouts on every blocking call, static
  creation of RTOS objects, and no dynamic task creation after start-up. These are design rules
  rather than MISRA rules, but they support MISRA's goals of determinism and analysability.
- **CERT C, CON rules** on locking order, condition loops and not destroying locked mutexes apply
  directly to RTOS mutexes and semaphores.

## 6. Interview questions

1. **[CORE]** Mutex vs binary semaphore?
   <details><summary>Answer</summary>

   A mutex has an owner (only the taker may give it), supports priority inheritance (and
   recursion if recursive), and must not be used from ISRs. It exists for mutual exclusion. A
   binary semaphore has no owner, can be given from an ISR or another task, and exists for
   signalling. Using a semaphore as a lock loses inheritance and invites inversion.
   </details>
2. **[CORE]** What is priority inversion? How do RTOSes bound it?
   <details><summary>Answer</summary>

   A high-priority task waits for a lock held by a low-priority task, and medium-priority tasks
   preempt the holder, so the high task effectively runs at low priority for an unbounded time.
   Priority inheritance (the holder temporarily gets the waiter's priority) or the priority
   ceiling protocol bounds it to one critical section.
   </details>
3. **[CORE]** How do you defer work from an ISR to a task in FreeRTOS?
   <details><summary>Answer</summary>

   Keep the ISR minimal: acknowledge the hardware, capture the data, then
   `xQueueSendFromISR`/`vTaskNotifyGiveFromISR`/`xSemaphoreGiveFromISR` with a woken flag, then
   `portYIELD_FROM_ISR(woken)`. A handler task blocks on that object with a timeout and does the
   processing.
   </details>
4. **[CORE]** Why are there FromISR versions of APIs?
   <details><summary>Answer</summary>

   ISRs can't block and run outside task context. FromISR variants never block, use an
   interrupt-safe critical section, and return whether a context switch is needed, which the
   ISR requests at exit, instead of switching inside the call.
   </details>
5. When are task notifications better than semaphores or queues, and when not?
   <details><summary>Answer</summary>

   Better for waking one known task from an ISR or another task: faster, and no extra object.
   Not suitable for multiple receivers, for queuing more than a 32-bit value, or when the sender
   must block until there's space.
   </details>
6. **[CORE]** Critical section vs mutex in FreeRTOS?
   <details><summary>Answer</summary>

   `taskENTER_CRITICAL` masks interrupts (up to `configMAX_SYSCALL_INTERRUPT_PRIORITY`) and stops
   switches. It's very cheap but adds interrupt latency, and you must not block inside. A mutex
   only excludes tasks using it, allows blocking inside, and has inheritance, at higher cost.
   Use critical sections for a few instructions, mutexes for longer sections.
   </details>
7. What happens if an ISR with a high hardware priority calls `xQueueSendFromISR` on Cortex-M?
   <details><summary>Answer</summary>

   If its priority is above `configMAX_SYSCALL_INTERRUPT_PRIORITY` (a numerically lower value),
   the kernel's critical sections don't mask it, so it can corrupt kernel data structures. With
   `configASSERT` enabled, the port's `portASSERT_IF_INTERRUPT_PRIORITY_INVALID` catches it.
   </details>
8. How should an ISR behave when the queue it feeds is full?
   <details><summary>Answer</summary>

   Never wait. Drop (newest or oldest, by policy), increment an overrun counter that tasks can
   report, and size the queue from the worst-case burst. Or use overwrite semantics if only the
   latest value matters.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement (FreeRTOS) | [A two-stage queue pipeline](exercises/01_warmup_queue_pipeline/exercise.c) |
| 02 | warm-up | implement (FreeRTOS) | [Signal a task with a binary semaphore](exercises/02_warmup_binary_semaphore_signal/exercise.c) |
| 03 | core | implement (FreeRTOS) | [Protect a shared log with a mutex](exercises/03_core_mutex_shared_log/exercise.c) |
| 04 | core | find the bug (FreeRTOS) | [The high-priority task that waits for everyone](exercises/04_core_find_bug_priority_inversion/exercise.c) |
| 05 | core | implement (FreeRTOS) | [Count every event with task notifications](exercises/05_core_task_notification_counting/exercise.c) |
| 06 | interview | implement (FreeRTOS) | [Wait for subsystems with an event group](exercises/06_interview_event_group_startup/exercise.c) |
| 07 | interview | implement (FreeRTOS) | [ISR-to-task pipeline that never blocks the ISR](exercises/07_interview_isr_to_task_pipeline/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Richard Barry and the FreeRTOS team, *Mastering the FreeRTOS Real Time Kernel* (FreeRTOS Kernel
  Book, free on GitHub): Chapter 5 "Queue Management", Chapter 7 "Interrupt Management" (7.3
  deferred interrupt processing), Chapter 8 "Resource Management" (8.3.2 priority inversion,
  8.3.3 priority inheritance), Chapter 9 "Event Groups", Chapter 10 "Task Notifications".
- Mike Jones, "What really happened on Mars?" (1997), and Glenn Reeves's follow-up account from
  JPL, on the Pathfinder priority inversion.
- L. Sha, R. Rajkumar, J. Lehoczky, "Priority Inheritance Protocols: An Approach to Real-Time
  Synchronization" (IEEE Transactions on Computers, 1990).
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed.: the
  chapters on interrupt priority levels and on using an embedded OS (PendSV, SVC).
