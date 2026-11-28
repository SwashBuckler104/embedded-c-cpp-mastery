# 01 · Warm-up · Timeouts that survive tick-counter wrap-around

**Type:** implement · **Time:** 10 min

Every RTOS and super-loop keeps a 32-bit tick counter. At 1 kHz it wraps after 49.7 days, which
is exactly the kind of uptime that ships. Code that compares absolute tick values
(`if (now >= deadline)`) breaks at the wrap. Code that compares **differences** in unsigned
arithmetic doesn't.

```c
/* true once at least `timeout` ticks have passed since `start` (wrap-safe). */
bool ticks_elapsed(uint32_t now, uint32_t start, uint32_t timeout);
/* true if a is later than b, assuming they are less than 2^31 ticks apart. */
bool tick_after(uint32_t a, uint32_t b);
/* Ticks remaining until `deadline` (0 if it has passed), wrap-safe. */
uint32_t ticks_until(uint32_t now, uint32_t deadline);
```

<details><summary>Hint 1</summary>

`now - start` is the elapsed time even when `now` has wrapped past zero, because unsigned
subtraction is modular.
</details>
<details><summary>Hint 2</summary>

`tick_after(a, b)`: `(int32_t)(a - b) > 0`. Converting the difference to signed interprets it
as "within ±2^31". (That conversion is implementation-defined, and GCC/Clang wrap. The fully
portable form is `(a - b) - 1u < 0x7FFFFFFFu`.)
</details>
<details><summary>Hint 3</summary>

`ticks_until`: if the deadline is after `now`, return `deadline - now`, else 0.
</details>
