# 03 · Core · Q16.16 multiply and divide

**Type:** implement · **Time:** 25 min

Q16.16 (`int32_t`, 16 fraction bits) is a common format for control code on MCUs without an FPU:
range ±32768 with a resolution of 1.5e-5. Write its two non-trivial operations:

```c
int32_t q16_mul(int32_t a, int32_t b);   /* a * b, rounded to nearest (ties toward +inf), saturated */
int32_t q16_div(int32_t a, int32_t b);   /* a / b, rounded to nearest (ties away from zero), saturated;
                                            b == 0 saturates with the sign of a (0 / 0 -> 0) */
```

## Constraints
- Use a 64-bit intermediate. No floating point.
- Saturate to `[INT32_MIN, INT32_MAX]` raw. Never overflow.
- Right shifts of negative values are implementation-defined in C (GCC and Clang shift
  arithmetically). You may rely on that, but say so in a comment.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Multiply: `p = (int64_t)a * b` has 32 fraction bits. `(p + 0x8000) >> 16` rounds to nearest.
</details>
<details><summary>Hint 2</summary>

Divide: scale the dividend first, `n = (int64_t)a << 16` (or `* 65536`), then divide by `b`. To round
away from zero, add `|b| / 2` to `|n|` before dividing magnitudes, then restore the sign.
</details>
<details><summary>Hint 3</summary>

Saturate the 64-bit result before narrowing: compare with `INT32_MAX` and `INT32_MIN`.
</details>
