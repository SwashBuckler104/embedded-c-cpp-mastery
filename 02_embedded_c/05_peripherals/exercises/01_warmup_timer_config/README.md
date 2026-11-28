# 01 · Warm-up · Choose prescaler and auto-reload for a timer frequency

**Type:** implement · **Time:** 15-20 min

A 16-bit timer divides its input clock twice: `f = f_clk / ((PSC + 1) * (ARR + 1))`, with both
`PSC` and `ARR` in 0..65535. For PWM you want the *largest* `ARR` (the most duty-cycle steps), so
pick the *smallest* prescaler that makes `ARR` fit.

```c
/* Find PSC and ARR for f_target (Hz). Let N = round(f_clk / f_target); use the smallest
 * divider P = PSC + 1 with ceil(N / P) <= 65536, then ARR + 1 = round(N / P).
 * Returns false if f_target is 0, above f_clk, or N > 65536 * 65536. */
bool timer_config(uint32_t f_clk, uint32_t f_target, uint32_t *psc, uint32_t *arr);

/* CCR for a duty cycle in per mille (0..1000) of a period with this ARR, rounded.
 * 1000 per mille must give CCR = ARR + 1 (output always active). */
uint32_t pwm_ccr(uint32_t arr, uint32_t duty_permille);
```

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Compute `N` in 64-bit arithmetic: `(f_clk + f_target / 2) / f_target`.
</details>
<details><summary>Hint 2</summary>

Smallest `P` with `N / P <= 65536` (rounded up): `P = ceil(N / 65536)`, at least 1.
</details>
<details><summary>Hint 3</summary>

`pwm_ccr = (duty * (arr + 1) + 500) / 1000`. Use `arr + 1`, the number of counts per period, not
`arr`.
</details>
