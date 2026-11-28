# FreeRTOS: tasks and scheduling

## 1. Why it matters

FreeRTOS is the most widely deployed RTOS on microcontrollers, and its model (fixed-priority
preemptive scheduling with blocking APIs) is shared by Zephyr, ThreadX, µC/OS and most flight
and motor-control firmware. Knowing exactly which task runs when, why a periodic task drifts,
how stack and memory are allocated, and how to check that a task set meets its deadlines is
the core of an RTOS interview. All lessons here run FreeRTOS's real kernel on its POSIX port,
so the scheduling decisions you observe are the ones it makes on a Cortex-M.

## 2. Mental model

The scheduler always runs **the highest-priority task that is Ready**. Every API that waits
(delay, queue receive, semaphore take) moves the caller to **Blocked**, which is what lets
lower priorities run. The **tick interrupt** (here 1 kHz) advances time, wakes delayed tasks,
and time-slices between Ready tasks of equal priority.

```
                 xTaskCreate             scheduler picks highest Ready
   (created) ------------------> READY <=================================> RUNNING
                                  ^  ^      preempted by higher priority      |  |
          event / timeout / tick  |  |                                        |  |
                                  |  +--------- vTaskResume ---------+        |  |
                              BLOCKED <------- vTaskDelay, queue/sem wait ----+  |
                                                                     SUSPENDED <-+ vTaskSuspend

 priority
   3 |      H runs ............. H blocks              H wakes (tick) - preempts L
   2 |                M                                                          M
   1 |  L ....................................... L ... L (preempted)  ...  L resumes
     +-----------------------------------------------------------------------------> ticks
```

Key consequences:
- A task that never blocks **starves** every lower-priority task.
  [examples/priorities_and_starvation.c](examples/priorities_and_starvation.c) shows a
  priority-1 task that never runs at all.
- Equal-priority Ready tasks share the CPU one tick at a time (`configUSE_TIME_SLICING`).
- Making a higher-priority task Ready (resume, give a semaphore, send to a queue) switches to it
  **immediately**, inside that API call.

## 3. Core concepts

### 3.1 Creating tasks with static memory
[examples/two_tasks_priorities.c](examples/two_tasks_priorities.c):

```c
static StaticTask_t s_tcb;
static StackType_t s_stack[STACK_WORDS];
xTaskCreateStatic(fn, "name", STACK_WORDS, arg, priority, s_stack, &s_tcb);
vTaskStartScheduler();   /* never returns on an MCU (it does here after vTaskEndScheduler) */
```

With `configSUPPORT_STATIC_ALLOCATION`, nothing comes from the FreeRTOS heap. The application
also provides the idle and timer task memory (`common/freertos/freertos_hooks.c`). A task
function must never return: loop forever, or end with `vTaskDelete(NULL)`.

### 3.2 Task states
[examples/task_states.c](examples/task_states.c) shows `eTaskGetState` reporting Blocked,
Suspended and Running. Suspension has no timeout and is not an event. Prefer blocking on a
notification or queue, so a forgotten resume can't hang the system.

### 3.3 Periodic tasks: `vTaskDelay` vs `xTaskDelayUntil`
[examples/delay_vs_delay_until.c](examples/delay_vs_delay_until.c): with a 10-tick period and 3
ticks of work, `vTaskDelay(10)` gives a 13-tick period that drifts forever. `xTaskDelayUntil`
schedules wake-ups on an exact grid. In V11 it returns `pdFALSE` when the deadline already
passed, which is how you count overruns (exercise 03).

### 3.4 Stack sizing
Stack depth is given in **words**, not bytes. Size it from measurement (FreeRTOS's
`uxTaskGetStackHighWaterMark` paints the stack, `03_memory_deep_dive/01_storage_layout`), and add
margin for ISRs if the port doesn't use a separate interrupt stack (Cortex-M uses MSP for
handlers, so it does). Turn on `configCHECK_FOR_STACK_OVERFLOW` (method 2 checks a canary
pattern at each context switch). **Host caveat:** the POSIX port runs each task on a normal
pthread stack, so stack sizes and high-water marks aren't meaningful in these lessons. They are
on target.

### 3.5 The tick and time
Everything is in ticks: `pdMS_TO_TICKS(ms)` converts. The tick count is 32-bit and wraps (49.7
days at 1 kHz), so compare durations, never absolute values (exercise 01). Tickless idle
(`configUSE_TICKLESS_IDLE`) stops the tick in low power, which is why your code must not assume
a tick arrives every millisecond.

### 3.6 No RTOS: the cooperative super-loop
A timer ISR increments `now`, and the main loop runs each due task to completion (exercise 04).
It's deterministic and tiny, but one slow task delays everyone. That's the trade-off an RTOS's
preemption removes.

### 3.7 Will the deadlines be met? Rate-monotonic analysis
Give shorter periods higher priorities (rate-monotonic). Check the Liu & Layland bound
`Σ C/T ≤ n(2^{1/n} − 1)` for a quick yes, and **response-time analysis** for an exact answer:
`R = C + Σ ⌈R/Tⱼ⌉ Cⱼ` over the higher-priority tasks (exercise 06).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| A high-priority task that polls instead of blocking | starves everything below it |
| `vTaskDelay` for periodic work | period = delay + execution time: drift and jitter |
| Stack size in bytes where words are expected | 4× (or 8×) too much or too little |
| Returning from a task function | undefined (`configASSERT` or a crash) |
| Calling blocking APIs before `vTaskStartScheduler` or from ISRs | assertion, or a deadlock |
| Comparing absolute tick values | failure after 49.7 days of uptime |
| Priorities assigned by "importance" instead of rate or deadline | missed deadlines despite low load |
| Many tasks at the same priority doing busy work | time slicing hides the design problem until load grows |

## 5. MISRA / CERT lens

- MISRA C doesn't cover RTOS APIs directly, but its rules on dynamic memory (21.3) are why static
  creation (`xTaskCreateStatic`) is preferred in safety projects, and its rules on recursion and
  declarations support bounded, analysable stacks.
- The FreeRTOS kernel itself is developed against MISRA C:2012 with documented deviations. SAFERTOS
  is the derivative certified for IEC 61508 and ISO 26262.
- **CERT C, CON rules** on thread lifetime apply to tasks: don't let a task return, and don't
  destroy synchronisation objects that are still in use.

## 6. Interview questions

1. **[CORE]** How does the FreeRTOS scheduler choose the next task?
   <details><summary>Answer</summary>

   It always runs the highest-priority task in the Ready state. Equal priorities round-robin on
   each tick if time slicing is enabled. A higher-priority task becoming Ready preempts
   immediately, from a task API call or from an ISR via `portYIELD_FROM_ISR`.
   </details>
2. **[CORE]** `vTaskDelay` vs `vTaskDelayUntil`?
   <details><summary>Answer</summary>

   `vTaskDelay(n)` blocks for n ticks from *now* (relative), so the period includes execution
   time and drifts. `xTaskDelayUntil(&last, n)` wakes at `last + n` (absolute), giving a fixed
   period, and returns `pdFALSE` if that time had already passed.
   </details>
3. **[CORE]** Name the task states and what moves a task between them.
   <details><summary>Answer</summary>

   Running; Ready (could run, waiting for the CPU); Blocked (waiting for time or an event, with a
   timeout); Suspended (`vTaskSuspend`, no timeout, until `vTaskResume`); Deleted (awaiting
   clean-up by the idle task, for dynamically created tasks).
   </details>
4. **[CORE]** How do you size a task's stack?
   <details><summary>Answer</summary>

   Estimate with `-fstack-usage` and call-graph analysis, then measure the worst case with
   `uxTaskGetStackHighWaterMark` (stack painting) under the heaviest path, and add margin.
   Enable `configCHECK_FOR_STACK_OVERFLOW`. Remember the depth is in words.
   </details>
5. Preemptive vs cooperative scheduling?
   <details><summary>Answer</summary>

   Preemptive: the kernel switches tasks when a higher priority becomes Ready, giving bounded
   latency for important tasks but needing protection of shared data. Cooperative: tasks yield
   voluntarily, which is simpler (fewer races) but one long task delays everyone.
   </details>
6. **[CORE]** How do you check that a task set is schedulable?
   <details><summary>Answer</summary>

   Rate-monotonic priorities. A quick sufficient test is `U ≤ n(2^{1/n} − 1)`. The exact test is
   response-time analysis, `R = C + Σ ⌈R/Tⱼ⌉ Cⱼ`, until it converges, with `R ≤ deadline`. Add
   blocking, jitter and ISR load for real systems.
   </details>
7. Why prefer static allocation for RTOS objects?
   <details><summary>Answer</summary>

   Memory use is known at link time and creation can't fail at run time. There's no heap
   fragmentation and it's MISRA-friendly. It's also visible in the map file.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Timeouts that survive tick wrap-around](exercises/01_warmup_wrap_safe_ticks/README.md) |
| 02 | warm-up | implement (FreeRTOS) | [Create tasks with static memory](exercises/02_warmup_create_static_tasks/README.md) |
| 03 | core | implement (FreeRTOS) | [Drift-free periodic task with deadline-miss detection](exercises/03_core_periodic_task/README.md) |
| 04 | core | implement | [A time-triggered cooperative scheduler](exercises/04_core_cooperative_scheduler/README.md) |
| 05 | core | predict (FreeRTOS) | [Who runs when?](exercises/05_core_predict_preemption_order/README.md) |
| 06 | interview | implement | [Rate-monotonic analysis](exercises/06_interview_rate_monotonic_analysis/README.md) |

```sh
cmake --preset freertos && cmake --build --preset freertos
ctest --preset freertos -L exercise -R freertos_tasks --output-on-failure
```

## 8. Further reading

- Richard Barry and the FreeRTOS team, *Mastering the FreeRTOS Real Time Kernel* (FreeRTOS Kernel
  Book, free on GitHub): Chapter 4 "Task Management" (including 4.7.5 on `vTaskDelayUntil`) and
  Chapter 3 "Heap Memory Management" (static allocation).
- FreeRTOS Reference Manual and freertos.org API pages: `xTaskCreateStatic`, `xTaskDelayUntil`,
  `uxTaskGetStackHighWaterMark`.
- C. L. Liu and J. W. Layland, "Scheduling Algorithms for Multiprogramming in a Hard-Real-Time
  Environment" (JACM, 1973).
- Hassan Gomaa, *Real-Time Software Design for Embedded Systems*: the chapters on real-time
  scheduling and performance analysis.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the chapter on task
  scheduling and RTOS use.
