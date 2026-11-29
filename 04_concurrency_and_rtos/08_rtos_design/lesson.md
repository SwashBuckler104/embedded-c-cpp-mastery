# RTOS design: scheduling analysis, blocking, jitter and deferred interrupts

## 1. Why it matters

A flight controller, a motor drive or a robot arm is correct only if its outputs are right **and
on time**. An RTOS gives you priorities; it doesn't tell you whether the 1 kHz attitude loop will
still meet its deadline once telemetry, logging and a new obstacle detector share the CPU, or how
long the CAN interrupt can delay it. Response-time analysis answers that before the hardware does,
and the design rules here (deadline-monotonic priorities, bounded blocking, short ISRs) are what
make the analysis hold.

## 2. Mental model

```
 a periodic task i:   C_i worst-case execution time, T_i period, D_i deadline (<= T_i)

    release        start          finish            deadline       next release
      │◄─ J_i ─►│                     │                 │                │
      ├─────────┼──────[run]─[preempted]─[run]──────────┤                │
      │◄──────────────── response time R_i ────────────►│                │
                                                         ◄── slack ──►

 R_i  =  J_i  +  C_i  +  B_i  +  interference from everything above it
          │       │       │        Σ ceil((w + J_j)/T_j) · C_j   (tasks and ISRs)
          │       │       └── blocking: a LOWER-priority task holding a resource i needs
          │       └── its own work (+ context switches)
          └── release jitter: released by a tick or polling, so it starts late

 priority:   ISRs  >  tasks by deadline (shorter = higher)  >  idle
```

The worst case for a task is the **critical instant**: released together with every
higher-priority task, after a lower-priority task has just taken a resource it needs.

## 3. Core concepts

### 3.1 Utilisation and the quick tests
`U = Σ Cᵢ/Tᵢ`. Above 1, nothing works. With rate-monotonic priorities (shorter period, higher
priority) and deadlines equal to periods, `U ≤ n(2^(1/n) − 1)` (about 0.69 for large n)
guarantees every deadline: sufficient, not necessary (exercise 01). Harmonic periods (each
dividing the next) are schedulable up to U = 1, and they keep the **hyperperiod**, after which the
schedule repeats, short.

### 3.2 Response-time analysis is exact
Iterate `w = Cᵢ + Σ ⌈w/Tⱼ⌉ Cⱼ` over higher-priority tasks until it converges or passes the
deadline. For the basic model this is exact: a simulation from the critical instant finds the same
worst case ([examples/fixed_priority_simulator.c](examples/fixed_priority_simulator.c), exercise 02).
A set with U = 0.83 can fail the Liu & Layland test and still pass RTA.

### 3.3 What real systems add
([examples/rta_blocking_jitter.c](examples/rta_blocking_jitter.c), exercise 03)
- **Interrupts** are the highest-priority "tasks": their handler time and minimum inter-arrival
  time go into every task's interference. Long ISRs hurt everyone.
- **Context switches** cost time on every preemption: add them to C.
- **Release jitter**: a task released from the tick or a polled flag starts up to J late, and its
  releases can bunch up, adding interference below it.
- **Deadlines shorter than periods**: rate-monotonic isn't optimal any more; **deadline-monotonic**
  priority assignment is.

### 3.4 Blocking must be bounded
When a high-priority task waits for a mutex that a low-priority task holds, any medium-priority
task can preempt the holder: **priority inversion**, unbounded without a protocol. **Priority
inheritance** (FreeRTOS mutexes) raises the holder to the waiter's priority; blocking is bounded but
can chain across several resources. The **priority ceiling protocol** gives each resource a ceiling
(its highest-priority user): a task is blocked by at most one lower-priority critical section, and
deadlock is impossible (exercise 04). Keep critical sections short; their length is `Bᵢ`.

### 3.5 Fixed priority versus EDF
Earliest-deadline-first scheduling meets all implicit deadlines whenever U ≤ 1, beating fixed
priorities on paper (exercise 05). Most RTOSes still use fixed priorities: O(1) scheduling,
predictable per-task behaviour, and graceful overload, where the lowest priorities miss first
instead of everyone.

### 3.6 Deferred interrupt processing
An ISR runs above every task, so its time is charged to all of them. Keep it to the minimum:
read the data, clear the source, hand off, and return; do the protocol parsing, logging or
computation in a task whose priority you choose ([examples/deferred_interrupt.c](examples/deferred_interrupt.c)).
The hand-off must **count**: a lock-free ring buffer, a counting semaphore, a stream buffer or a
task notification used as a counter. A flag loses bursts, and clearing it after processing erases
an interrupt that arrived meanwhile (exercise 06). FreeRTOS calls this pattern deferred interrupt
handling; `xTimerPendFunctionCallFromISR` runs the deferred part in the timer service task.

### 3.7 Jitter and margins
Control loops care about **output jitter** as much as deadlines: a loop that writes its actuator
command at a varying point in its period injects a varying delay. Common fixes: read inputs and
write outputs at fixed points (from a timer ISR or at the start of the next period), and give
control tasks the highest task priorities. Measured "worst-case" execution times are optimistic,
so keep margins and use sensitivity analysis to know how much a task can grow (exercise 08).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| priorities by "importance" instead of by deadline | important but slow tasks starve fast ones; deadlines missed at low U |
| long work in ISRs | every task's response time grows; other interrupts are delayed |
| flag-based ISR-to-task hand-off | bursts collapse to one event; events arriving during processing are lost |
| binary semaphore used for mutual exclusion | no priority inheritance: unbounded inversion |
| a mutex held across a blocking call (I/O, delay) | the blocking term becomes the I/O time |
| a task released by polling a flag every N ms | release jitter up to N ms |
| analysing with average execution times | the analysis says yes; the worst case says no |
| `vTaskDelay` for periodic tasks | period drifts by the execution time; use `vTaskDelayUntil` |
| assuming U < 1 means schedulable under fixed priorities | it doesn't; run RTA |
| ignoring the tick and context-switch overhead | a few percent of CPU that the analysis didn't count |

## 5. MISRA / CERT lens

- MISRA C doesn't cover scheduling; functional-safety standards (IEC 61508, ISO 26262, DO-178C)
  require evidence that timing requirements are met, typically worst-case execution time analysis
  plus schedulability analysis, and freedom from interference between partitions of different
  criticality.
- Their guidance on interrupts matches section 3.6: short handlers, defined priorities, and
  bounded interrupt latency.
- **CERT C:** CON35-C (lock in a predefined order: ceilings remove the need), CON43-C (no data
  races between ISRs and tasks), and SIG30-C/SIG31-C, whose host-side intent (do only
  async-safe work in handlers, don't touch shared objects from them) is the same discipline as for
  ISRs.

## 6. Interview questions

1. **[CORE]** How do you assign priorities to periodic tasks on an RTOS?
   <details><summary>Answer</summary>

   By rate (shorter period, higher priority) when deadlines equal periods, or by deadline
   (deadline-monotonic) when they're shorter. Both are optimal among fixed-priority schemes for
   their model. Not by "importance": a slow important task at high priority makes fast tasks miss
   their deadlines at low utilisation.
   </details>
2. **[CORE]** How do you check that a task set meets its deadlines?
   <details><summary>Answer</summary>

   Quick sufficient check: the Liu & Layland bound. Exact check: response-time analysis per task,
   `R = C + B + Σ ⌈(R + Jⱼ)/Tⱼ⌉ Cⱼ` plus ISR interference, iterated to a fixed point and compared
   with the deadline. Then measure on target: execution times, deadline-miss counters, idle time.
   </details>
3. **[CORE]** What is priority inversion, and how is it bounded?
   <details><summary>Answer</summary>

   A high-priority task waits for a resource held by a low-priority task, which is preempted by
   medium-priority tasks, so the high task waits for unrelated work. Priority inheritance raises
   the holder to the waiter's priority; the priority ceiling protocol raises it to the resource's
   ceiling and limits blocking to one critical section. The Mars Pathfinder resets in 1997 are the
   classic case: a mutex created without inheritance enabled.
   </details>
4. **[CORE]** What belongs in an ISR, and what should be deferred?
   <details><summary>Answer</summary>

   The ISR reads time-critical data, clears the interrupt source, pushes data into a queue or ring
   and signals a task (counting, not with a flag). Parsing, computation, logging, anything that
   blocks or takes long goes into a task at an appropriate priority, where it's accounted for in
   the analysis and can be preempted by more urgent work.
   </details>
5. What is release jitter, and why does it matter?
   <details><summary>Answer</summary>

   Variation in when a task becomes ready relative to its nominal release (tick granularity,
   polling, interrupt latency). It increases the task's own response time and, because jittered
   releases can bunch up, the interference it causes to lower-priority tasks.
   </details>
6. Why don't most RTOSes use EDF if it can reach 100 % utilisation?
   <details><summary>Answer</summary>

   Fixed priorities are simpler and cheaper at run time, well supported by tools and standards,
   and degrade gracefully on overload (the lowest priorities miss first). EDF needs deadline
   bookkeeping on every release and can make every task miss under overload.
   </details>
7. How much execution time can you add to the system?
   <details><summary>Answer</summary>

   Not `1 − U`. Place the new work at its priority, then find the largest WCET that keeps every
   task schedulable under RTA (sensitivity analysis, by binary search), and keep a margin because
   measured WCETs are optimistic.
   </details>
8. How do you reduce output jitter in a control loop?
   <details><summary>Answer</summary>

   Sample inputs and write outputs at fixed instants (from a timer interrupt or at the start of the
   next period), give the control task a high priority with a short, bounded execution time, and
   keep ISRs and critical sections above it short.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Hyperperiod, utilisation and the Liu & Layland test](exercises/01_warmup_hyperperiod_utilisation/README.md) |
| 02 | warm-up | predict the output | [Predict the schedule](exercises/02_warmup_predict_schedule/README.md) |
| 03 | core | implement | [RTA with ISRs, context switches, blocking and jitter](exercises/03_core_rta_isrs_blocking_jitter/README.md) |
| 04 | core | implement | [Blocking terms: priority ceiling versus priority inheritance](exercises/04_core_blocking_terms/README.md) |
| 05 | core | implement | [Simulate it: EDF versus fixed priority](exercises/05_core_edf_vs_fixed_priority/README.md) |
| 06 | core | find the bug | [The receive path that drops bytes under load](exercises/06_core_find_bug_deferred_handoff/README.md) |
| 07 | interview | quiz | [Real-time design](exercises/07_interview_rtos_design_quiz/README.md) |
| 08 | interview | implement | [How much CPU can the new feature have?](exercises/08_interview_wcet_budget/README.md) |

```sh
cmake --preset debug && cmake --build --preset debug
ctest --preset debug -L exercise -R _04_rtos_design --output-on-failure
```

## 8. Further reading

- C. L. Liu and James W. Layland, "Scheduling Algorithms for Multiprogramming in a Hard-Real-Time
  Environment", *Journal of the ACM* 20(1), 1973: rate-monotonic scheduling and its utilisation
  bound, and EDF.
- Lui Sha, Ragunathan Rajkumar and John P. Lehoczky, "Priority Inheritance Protocols: An Approach
  to Real-Time Synchronization", *IEEE Transactions on Computers* 39(9), 1990: priority
  inheritance and the priority ceiling protocol.
- Neil Audsley, Alan Burns, Mike Richardson, Ken Tindell and Andy Wellings, "Applying New
  Scheduling Theory to Static Priority Pre-emptive Scheduling", *Software Engineering Journal*,
  1993: response-time analysis with blocking and release jitter.
- Giorgio C. Buttazzo, *Hard Real-Time Computing Systems*, 3rd ed. (Springer, 2011): the chapters
  on periodic task scheduling, fixed priorities versus EDF, and resource access protocols.
- Alan Burns and Andy Wellings, *Real-Time Systems and Programming Languages*, 4th ed.
  (Addison-Wesley, 2009): scheduling analysis and its use in practice.
- FreeRTOS documentation (free): "Deferred interrupt handling" and the API reference for
  `xTimerPendFunctionCallFromISR`, task notifications and stream buffers.
