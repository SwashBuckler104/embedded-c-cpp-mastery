# 03 · Core · Find a PLL configuration for a target clock

**Type:** implement · **Time:** 30 min

A PLL turns a crystal (HSE) into a fast system clock: `VCO = HSE / M * N`, `SYSCLK = VCO / P`,
and a second output `VCO / Q` feeds USB, which needs exactly 48 MHz. This exercise's part
(modelled on the STM32F4) has these rules:

| Quantity | Allowed |
|---|---|
| `M` | 2..63, and the VCO input `HSE / M` must be within 1..2 MHz |
| `N` | 50..432, and the VCO output must be within 100..432 MHz |
| `P` | 2, 4, 6 or 8; `SYSCLK` at most 168 MHz |
| `Q` | 2..15; `VCO / Q` at most 48 MHz, and exactly 48 MHz when USB is used |

```c
typedef struct { uint32_t m, n, p, q; } pll_cfg_t;

/* Find a configuration giving exactly sysclk_hz. Search M upward from the smallest valid value
 * (the highest VCO input, which gives the least jitter), and for each M try P = 2, 4, 6, 8 in
 * order; take the first combination that satisfies every rule. Q is then 48 MHz exactly if
 * need_usb48, otherwise the smallest Q that keeps VCO / Q <= 48 MHz.
 * Returns false (out untouched) if no combination works. */
bool pll_find(uint32_t hse_hz, uint32_t sysclk_hz, bool need_usb48, pll_cfg_t *out);

/* Timer kernel clock for a timer on an APB bus divided by apb_div (1, 2, 4, 8 or 16) from hclk:
 * the bus clock if apb_div is 1, otherwise twice the bus clock. */
uint32_t timer_clock_hz(uint32_t hclk_hz, uint32_t apb_div);
```

**Expected complexity:** at most 62 x 4 candidates.

```sh
ctest --preset debug -L exercise -R pll_config --output-on-failure
```

<details><summary>Hint 1</summary>

`N = SYSCLK * P * M / HSE` must be an integer: check `(uint64_t)sysclk * p * m % hse == 0`. Use
64-bit arithmetic, since `168 MHz * 8 * 63` doesn't fit in 32 bits.
</details>
<details><summary>Hint 2</summary>

The VCO input range sets the M range: `M >= ceil(HSE / 2 MHz)` and `HSE / M >= 1 MHz`. Compare in
integers: `hse <= 2000000 * m` and `hse >= 1000000 * m`.
</details>
<details><summary>Hint 3</summary>

With USB, the VCO must be a multiple of 48 MHz. 100 MHz with USB from any crystal is impossible:
the VCO would need to be a multiple of both 48 and 100 MHz (lcm 1200 MHz), above the VCO limit.
</details>
