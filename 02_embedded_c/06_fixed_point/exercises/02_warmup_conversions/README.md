# 02 · Warm-up · Convert between float and fixed point safely

**Type:** implement · **Time:** 20 min

Sensor drivers and control loops convert at the boundary: floats from configuration, fixed point
in the fast path. Every conversion must round (not truncate) and saturate (not overflow, which is
undefined for float-to-int).

```c
int16_t float_to_q15(float x);     /* round to nearest, saturate to [-1, 1 - 2^-15]; NaN -> 0 */
float   q15_to_float(int16_t q);
int32_t float_to_q16(float x);     /* Q16.16, same rules: saturate to [INT32_MIN, INT32_MAX] raw */
int32_t q15_to_q16(int16_t q);     /* exact */
int16_t q16_to_q15(int32_t q);     /* round to nearest (ties toward +infinity), saturate */
```

## Constraints
- Never convert a float that's out of range or NaN to an integer type (UBSan checks
  `float-cast-overflow`).
- `q16_to_q15` drops one fraction bit: round by adding 1 before an arithmetic shift right by 1.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Scale, round with `roundf` (or `lroundf`), compare with the limits *as floats*, and only then cast.
</details>
<details><summary>Hint 2</summary>

`32768.0f * x` for `x = 1.0` is 32768, which is out of range: saturate to 32767.
</details>
<details><summary>Hint 3</summary>

Q15 to Q16.16 is `(int32_t)q * 2`, one more fraction bit. The other way is `(q + 1) >> 1`,
saturated to the `int16_t` range.
</details>
