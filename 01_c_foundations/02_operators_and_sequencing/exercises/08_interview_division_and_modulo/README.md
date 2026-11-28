# 08 · Interview · Integer division and modulo done right

**Type:** implement · **Time:** 20-30 min

C's `/` truncates toward zero and `%` takes the sign of the dividend. That's rarely what
firmware wants: buffer counts round *up*, ring indices must stay non-negative after a
negative offset, and sensor scaling should round to *nearest*. Implement:

```c
uint32_t div_ceil_u32(uint32_t a, uint32_t b);     /* ceil(a / b), b > 0, no overflow for any a */
uint32_t div_round_u32(uint32_t a, uint32_t b);    /* nearest, halves up, b > 0, no overflow */
int32_t  div_floor_i32(int32_t a, int32_t b);      /* floor(a / b), b != 0, not (INT32_MIN, -1) */
uint32_t wrap_index(int32_t i, uint32_t n);        /* i mod n in [0, n), n > 0, any i */
```

Typical uses: `div_ceil_u32(bytes, 64)` DMA bursts, `div_round_u32(raw * 3300, 4095)` ADC to
mV, `wrap_index(head - 3, CAP)` to look three samples back in a ring buffer.

## Constraints
- No floating point and no 64-bit types.
- No undefined behaviour or wraparound for any allowed input (including `UINT32_MAX` and
  `INT32_MIN`).

**Expected complexity:** O(1).

## Follow-ups
- Why is `(a + b - 1) / b` a bug for `a` near `UINT32_MAX`?
- What does `-7 % 3` give in C? In Python? Which one does `wrap_index` match?
- How would you compute `wrap_index` when `n` is a power of two?

<details><summary>Hint 1</summary>

`ceil(a / b) == a / b + (a % b != 0)`. That can't overflow.
</details>
<details><summary>Hint 2</summary>

Round to nearest: add 1 when the remainder is at least half of `b`. Compare `a % b >= b - b / 2`
(which is `ceil(b / 2)`) instead of `2 * (a % b) >= b`, which can overflow.
</details>
<details><summary>Hint 3</summary>

Floor division: start from truncating `q = a / b` and `r = a % b`. If `r != 0` and `r` and `b`
have opposite signs, subtract 1. For `wrap_index`, convert carefully: for negative `i`, the
magnitude `0u - (uint32_t)i` is defined for all `i`; compute `m = magnitude % n`, and the
answer is `m == 0 ? 0 : n - m`.
</details>
