# 06 · Core · Find the bug: the 1 kHz PWM that isn't

**Type:** find the bug · **Time:** 10-15 min

A motor controller configures its PWM timer from a requested frequency and duty cycle:

```c
typedef struct { uint32_t psc, arr, ccr; } pwm_cfg_t;
/* f_pwm in Hz, duty in percent (0..100). The counter runs at f_clk / (psc + 1) and the period
 * is arr + 1 counts; the output is active while CNT < CCR. */
bool pwm_configure(uint32_t f_clk, uint32_t f_pwm, uint32_t tick_hz, uint32_t duty_pct, pwm_cfg_t *out);
```

Measured on a scope: at "1 kHz" the frequency is 999 Hz, at "20 kHz" it's 19.96 kHz, and the
"100 % duty" setting still produces a short low pulse every period, which the gate driver's
bootstrap capacitor happens to need but the brake mode doesn't tolerate. Find both bugs in
[`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

Write down the timer's frequency formula and plug in the register values the code computes.
</details>
<details><summary>Hint 2</summary>

The period is `ARR + 1` counts, so for `N` counts the register must hold `N - 1`. The prescaler has
the same off-by-one.
</details>
<details><summary>Hint 3</summary>

Duty: the output is active while `CNT < CCR`, and `CNT` runs `0..ARR`, so 100 % needs
`CCR = ARR + 1`. Compute the duty from the period in counts (`ARR + 1`), not from `ARR`.
</details>
