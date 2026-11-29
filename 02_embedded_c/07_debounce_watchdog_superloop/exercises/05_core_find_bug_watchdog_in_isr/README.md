# 05 · Core · Find the bug: the watchdog that never bites

**Type:** find the bug · **Time:** 10-15 min

A field unit froze: its main loop was stuck spinning on a sensor that had died, and it stayed
frozen for hours. It has a hardware watchdog with a 500 ms timeout, which should have reset it.

```c
void tick_isr(void);              /* 1 kHz timer interrupt */
void main_loop_iteration(void);   /* one pass of the background loop, normally every few ms */
```

The watchdog is kicked through `hw_watchdog_kick()` (provided by the test). The test runs the
system normally, then stops calling `main_loop_iteration` for two seconds of ticks, simulating the
hang, and expects the kicks to stop. Find the design bug in [`exercise.c`](exercise.c) and fix it.

<details><summary>Hint 1</summary>

Which context kicks the watchdog, and does that context keep running when the main loop hangs?
</details>
<details><summary>Hint 2</summary>

The timer interrupt keeps firing no matter what the main loop does. Kicking from it proves only that
interrupts work.
</details>
<details><summary>Hint 3</summary>

Make the kick depend on proof of life from the main loop: the loop sets a `volatile` flag every
pass, and the tick ISR kicks (every 100 ms) only if the flag was set since the last kick, then
clears it. Or kick from the main loop itself.
</details>
