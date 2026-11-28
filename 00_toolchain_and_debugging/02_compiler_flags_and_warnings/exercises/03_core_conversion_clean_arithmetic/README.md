# 03 · Core · Conversion-clean sensor arithmetic

**Type:** implement · **Time:** 25-30 min

This repository compiles everything with `-Wconversion -Wsign-conversion -Werror`. The lazy way
to get code through is to sprinkle casts until the compiler goes quiet, which hides exactly the
bugs those warnings exist to find (exercise 04). The right way is to choose types and operation
order so every narrowing is provably safe, and to cast only at those points, with a comment
saying why.

```c
uint16_t adc_to_mv(uint16_t raw, uint16_t vref_mv);   /* 12-bit ADC: round(raw * vref / 4095); raw > 4095 clamps */
uint8_t  checksum8(const uint8_t *p, size_t n);       /* sum of bytes modulo 256 */
int16_t  q15_mul(int16_t a, int16_t b);               /* round(a * b / 2^15), saturating */
uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz);  /* ceil(ms * tick_hz / 1000), saturating at UINT32_MAX */
```

## Constraints
- Must compile under this repository's flags (it will, or the build fails).
- No floating point.
- Every cast you write must be one you can justify in a comment: the value provably fits.
- Watch the edge cases: `raw = 4095, vref = 65535`; `q15_mul(-32768, -32768)` (the exact result
  is +1.0, which doesn't fit in Q15: saturate to 32767); `ms = UINT32_MAX`.

**Expected complexity:** O(1), O(n) for `checksum8`.

<details><summary>Hint 1</summary>

`adc_to_mv`: the product of two 16-bit values needs 32 bits. Compute in `uint32_t`, add half the
divisor to round, divide, and then the result is at most 65535, so the cast back is safe.
</details>
<details><summary>Hint 2</summary>

`q15_mul`: compute `(int32_t)a * b` (it fits), add `1 << 14` to round, shift right by 15
(arithmetic shift of a negative value is implementation-defined, but GCC and Clang shift
arithmetically; or divide carefully), then clamp to `[INT16_MIN, INT16_MAX]` before narrowing.
</details>
<details><summary>Hint 3</summary>

`ms_to_ticks`: compute in `uint64_t`: `(ms * hz + 999) / 1000`, and compare with `UINT32_MAX`
before converting back.
</details>
