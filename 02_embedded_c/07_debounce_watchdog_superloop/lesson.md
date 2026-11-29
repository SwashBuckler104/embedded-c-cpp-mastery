# Debouncing, watchdogs, state machines and the super-loop

## 1. Why it matters

Most small firmware is a super-loop: read inputs, step a few state machines, drive outputs, kick
the watchdog, repeat. The bugs live in the details: a button that registers three presses, a job
whose rate drifts or stops at the tick wrap, a parser that never resynchronises after one lost
byte, and a watchdog kicked from a timer interrupt that keeps a hung system "alive" forever.

## 2. Mental model

```
 raw contact:   ____|‾|_|‾‾|_|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_|‾|________     (bounce: 1-10 ms of chatter)
 sampled 1 ms:  0000101101111111111111111111111010100000000
 debounced:     ___________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_________     (changes after N equal samples)
                           ^ PRESSED event         ^ RELEASED event

 super-loop:    for (;;) {
                    now = ticks();                     one time base, read once per pass
                    for each job: if (now - job.last >= job.period) { job.last += job.period; run(); }
                    wdg_service();                     kick ONLY if every task checked in
                }

 watchdog:      task A ─checkin─┐
                task B ─checkin─┼─► supervisor ──all alive?──► kick hardware WDT
                task C ─checkin─┘          └── someone missing ──► stop kicking ──► reset
```

Every piece is a small state machine stepped at a fixed rate from the loop. No piece blocks, so
the loop's worst-case pass time bounds the latency of everything.

## 3. Core concepts

### 3.1 Debouncing
A mechanical contact bounces for a few milliseconds on both press and release. Sample it at a
fixed rate (1-10 ms) and change the debounced state only after the raw input has disagreed with it
for `N` consecutive samples ([examples/debounce_methods.c](examples/debounce_methods.c)):

```c
static bool counter_db(counter_db_t *d, bool raw, uint8_t n) {
    if (raw == d->stable) {
        d->count = 0;
    } else if (++d->count >= n) {
        d->stable = raw;
        d->count = 0;
    }
    return d->stable;
}
```

The shift-register variant keeps the last 8 samples in a byte and switches on `0xFF` or `0x00`.
Report **edges** (pressed, released), not levels, so the application acts once per press
(exercise 01). Never debounce by taking an interrupt on every edge: a bouncing contact can produce
an interrupt storm. If you need the edge interrupt to wake from sleep, disable it in the ISR and
debounce by polling.

### 3.2 State machines
Gestures, protocols and modes are state machines: an `enum` for the state, a `switch` stepped
with the current input and time, and explicit timeouts. Click, double-click and long-press from
one button need five states and two time limits (exercise 03). A byte-stream parser needs a
state per field, a length check, a checksum, and an inter-byte timeout that drops a half-received
frame so the parser resynchronises on the next start byte (exercise 07). Write the transition
table down first; a state with no path back to idle is a bug.

### 3.3 The super-loop and time
Read the tick once per pass, and compare with unsigned subtraction, `now - last >= period`, which
stays correct across the 32-bit wrap (49.7 days at 1 kHz). Advance with `last += period`, not
`last = now`, so a late pass doesn't accumulate drift ([examples/superloop.c](examples/superloop.c)).
A time-triggered scheduler formalises this: a table of tasks with periods and offsets, overrun
detection when a task's slot has already passed, and an explicit policy for missed slots (exercise
06). Long work is split into steps that each finish quickly.

### 3.4 Watchdogs
A hardware watchdog resets the MCU unless it's kicked within its timeout. Its job is to catch the
main loop or a task being stuck, so the kick must prove that the work is actually happening.
Kicking from a timer ISR proves only that interrupts still fire (exercise 05). With several
tasks, each checks in to a supervisor, and the supervisor kicks the hardware only when every task
has checked in within its own deadline; once a task misses, the failure latches and kicks stop
(exercise 04). On reboot, read the reset-cause register and log watchdog resets: they're the
evidence of a field bug. A window watchdog also resets on kicks that come too *early*, which
catches a loop that runs away.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| reacting to every raw edge | one press counted several times |
| edge interrupt on a bouncing contact | interrupt storm, starved main loop |
| `if (now >= last + period)` | stops firing (or fires constantly) at the tick wrap |
| `last = now` after a late pass | the rate drifts by the lateness every time |
| reading `ticks()` several times per pass | jobs in one pass disagree about the time |
| blocking `delay_ms()` inside the loop | every other job's latency grows by the delay |
| watchdog kicked from a timer ISR | a hung main loop is never reset (exercise 05) |
| watchdog kicked in several places | any one healthy path hides a dead one |
| parser without a timeout or length bound | one lost byte desynchronises it forever |
| state machine with an unhandled state or input | stuck state, or UB if a function pointer table is indexed out of range |
| tick counter shared with an ISR without `volatile` or atomic access | stale or torn reads (see [04 Interrupts](../04_interrupts/lesson.md)) |

## 5. MISRA / CERT lens

- MISRA C requires every `switch` to have a `default` and well-formed clauses, and asks that loops
  meant to run forever are clearly intended. Both shape how state machines and the super-loop are
  written: an unexpected state goes to a safe default.
- Functional-safety standards treat the watchdog as a diagnostic: it must monitor program flow (a
  supervisor with per-task check-ins, or a sequence check), not merely that the CPU is clocked.
- **CERT C:** INT30-C (unsigned wrap must be intended, as in tick arithmetic, and documented) and
  ARR30-C (state and table indices must be range-checked).

## 6. Interview questions

1. How do you debounce a button in software?
   <details><summary>Answer</summary>

   Sample at a fixed rate (say 1-5 ms) from a timer or the main loop, and accept a new level only
   after it has been stable for N samples (a counter, or a shift register compared with all-ones
   or all-zeros). Emit press and release events on changes of the debounced state. Avoid edge
   interrupts on a bouncing input.
   </details>
2. How do you schedule periodic work without an RTOS?
   <details><summary>Answer</summary>

   A super-loop or time-triggered scheduler driven by a 1 ms tick: each job has a period and a
   `last` time, runs when `now - last >= period`, and advances `last += period`. Jobs never block.
   Long work is split into steps. Measure worst-case pass time and detect overruns.
   </details>
3. Why `now - last >= period` instead of `now >= last + period`?
   <details><summary>Answer</summary>

   With unsigned arithmetic the subtraction gives the true elapsed time even after the counter
   wraps. `last + period` can wrap past `now`, making the comparison wrong until `now` wraps too.
   </details>
4. Where should the watchdog be kicked?
   <details><summary>Answer</summary>

   In one place in the main loop, and only after confirming that every task made progress (check-in
   flags or counters within deadlines). Never from a timer ISR, which keeps running when the main
   loop hangs. Log the reset cause at boot.
   </details>
5. What is a window watchdog, and why use one?
   <details><summary>Answer</summary>

   A watchdog that resets on a kick that comes too early as well as too late. It catches a loop
   that skips its work and kicks in a tight runaway path, which a plain watchdog would accept.
   </details>
6. How does a serial frame parser recover from a lost or corrupted byte?
   <details><summary>Answer</summary>

   It's a state machine that hunts for a start byte, bounds the length field, verifies a checksum
   or CRC, and returns to hunting on any error or on an inter-byte timeout. A frame format with a
   unique delimiter (COBS, SLIP) makes resynchronisation immediate.
   </details>
7. When does a super-loop stop being enough?
   <details><summary>Answer</summary>

   When jobs with very different deadlines can't be split into short enough steps, when the worst
   pass time exceeds the tightest deadline, or when blocking stacks (networking, file systems)
   are needed. Then move hard deadlines into interrupts, or use an RTOS with priorities.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [A counter debouncer with edge events](exercises/01_warmup_debounce_counter/README.md) |
| 02 | warm-up | quiz | [Debouncing, watchdogs and super-loops](exercises/02_warmup_robustness_quiz/README.md) |
| 03 | core | implement | [Click, double-click and long-press from one button](exercises/03_core_button_gestures/README.md) |
| 04 | core | implement | [A watchdog supervisor for several tasks](exercises/04_core_watchdog_supervisor/README.md) |
| 05 | core | find the bug | [The watchdog that never bites](exercises/05_core_find_bug_watchdog_in_isr/README.md) |
| 06 | core | implement | [A time-triggered cooperative scheduler](exercises/06_core_time_triggered_scheduler/README.md) |
| 07 | interview | implement | [A byte-by-byte frame parser that resynchronises](exercises/07_interview_frame_parser/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _02_debounce --output-on-failure
```

## 8. Further reading

- Jack Ganssle, *A Guide to Debouncing* (free, ganssle.com): measured bounce times of real
  switches, and hardware and software debouncers.
- Michael J. Pont, *Patterns for Time-Triggered Embedded Systems* (Addison-Wesley, 2001; free
  online from SafeTTy Systems): co-operative schedulers, task timing and watchdogs.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on state
  machines, the main loop and watchdogs.
- Miro Samek, *Practical UML Statecharts in C/C++*, 2nd ed. (Newnes, 2008): state machine coding
  techniques in C.
- Jack Ganssle, *The Firmware Handbook* (Newnes, 2004): the material on watchdog timer design.
