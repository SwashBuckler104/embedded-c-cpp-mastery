# 02 · Warm-up · Compute a UART baud-rate register and its error

**Type:** implement · **Time:** 15-20 min

An STM32 USART derives the bit rate from its clock with a fractional divider `USARTDIV`, encoded in
`BRR`:

- **Oversampling by 16:** `BRR = round(16 * USARTDIV) = round(f_clk / baud)`. The low 4 bits are
  the fraction, the rest the mantissa.
- **Oversampling by 8** (allows twice the bit rate): let `D = round(2 * f_clk / baud)`, which is
  `USARTDIV` in eighths. Then `BRR = (D & ~0xF) | ((D & 0x7) >> 1)`: the fraction keeps 3 bits,
  shifted right by one, and bit 3 must be 0.

Receivers tolerate roughly ±2-3 % total error between two ends, so the divider's error matters.

```c
/* Returns false if the result is invalid (USARTDIV < 1, i.e. BRR < 16 in 16x mode or D < 16 in
 * 8x mode) or the bit rate error exceeds +-2.5 %. On success stores BRR and the error in parts
 * per million (actual - requested) / requested. */
bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm);
```

The actual bit rate is `f_clk / BRR` (16x) or `2 * f_clk / D` (8x).

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Round-to-nearest division: `(a + b / 2) / b`.
</details>
<details><summary>Hint 2</summary>

Compute the error in 64-bit arithmetic: `((int64_t)actual - baud) * 1000000 / baud`.
</details>
<details><summary>Hint 3</summary>

At 42 MHz, 115200 baud with 16x oversampling gives `BRR = 365` (0x16D) and about -0.11 % error.
</details>
