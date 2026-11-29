# 02 · Warm-up · Quiz: debouncing, watchdogs and super-loops

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | A GPIO edge interrupt alone is a good way to count presses of a mechanical button. |
| 2 | Typical contact bounce lasts on the order of milliseconds. |
| 3 | Kicking the watchdog from a periodic timer interrupt, unconditionally, proves the main loop is still running. |
| 4 | A window watchdog also resets the system if it is kicked too *early*. |
| 5 | A good watchdog design kicks only after every monitored task has reported progress since the last kick. |
| 6 | In a super-loop, one job that blocks for 50 ms delays every other job by 50 ms. |
| 7 | `last = now;` and `last += period;` keep a periodic job's long-term rate equally exact when passes run late. |
| 8 | Firmware should record the reset cause (power-on, watchdog, brown-out, software) at start-up. |
| 9 | Debouncing can be done in hardware with an RC filter and a Schmitt-trigger input. |
| 10 | Disabling the watchdog during a long flash erase is safe practice in production firmware. |
| 11 | A state machine that handles every (state, event) pair explicitly, including "ignore", is easier to verify than nested `if`s on several boolean flags. |
| 12 | The independent watchdog runs from its own oscillator, so it keeps working if the main clock fails. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

A timer ISR keeps running even when the main loop is stuck in an infinite loop, so kicking from it
proves only that interrupts work.
</details>
<details><summary>Hint 2</summary>

`last = now` loses the lateness each time, so the period stretches. `last += period` keeps the
schedule anchored.
</details>
<details><summary>Hint 3</summary>

For long operations, split the work or kick between steps (with the watchdog's window in mind).
Never disable it: a fault during the erase is exactly when you need it.
</details>
