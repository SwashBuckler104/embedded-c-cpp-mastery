# 04 · Core · Find the bug: the tick counter that never moves

**Type:** find the bug (multi-file) · **Time:** 15 min

A SysTick interrupt increments a millisecond counter, and the application reads it for
timeouts. The counter is declared in a shared header. The ISR definitely runs (a breakpoint
in it hits), yet `app_uptime_ms()` always returns 0. Everything compiles and links without a
single warning.

The files are in [`exercise/`](exercise/): `tick.h`, `tick_isr.c` (the interrupt handler) and
`app.c`. Fix the bug. You may change any file in `exercise/`, but not the API in
[`api.h`](api.h):

```c
void systick_handler(void);     /* called once per millisecond by the "hardware" */
uint32_t app_uptime_ms(void);
```

<details><summary>Hint 1</summary>

How many `g_ticks` objects exist in the final program? Count the translation units that
include `tick.h`.
</details>
<details><summary>Hint 2</summary>

`static` at file scope means "a private copy for this `.c` file". A header pasted into two
`.c` files makes two private copies.
</details>
<details><summary>Hint 3</summary>

The header should *declare* (`extern volatile uint32_t g_ticks;`), and exactly one `.c` file
should *define* it. Even better, keep it `static` in `tick_isr.c` and export an accessor
function instead of the variable.
</details>

## Follow-ups
- Why doesn't the linker complain? (Two internal-linkage objects never clash.)
- Without `static` and with the definition left in the header, what does GCC 10+ report, and
  why did older GCC accept it? (`-fno-common` became the default in GCC 10, so you now get a
  "multiple definition" link error.)
- On a 32-bit MCU, is reading a `volatile uint32_t` written by an ISR safe without a critical
  section? Is incrementing it from two ISRs safe?
