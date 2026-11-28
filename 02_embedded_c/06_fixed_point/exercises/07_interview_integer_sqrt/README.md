# 07 · Interview · Integer square root, and a Q16.16 square root

**Type:** implement · **Time:** 20-30 min

"Compute the square root of a 32-bit integer without floating point." Vector magnitudes (a
2-D velocity, an IMU's acceleration norm), RMS current, and distance checks all need it on
FPU-less MCUs.

```c
uint16_t isqrt32(uint32_t x);        /* floor(sqrt(x)) */
uint32_t isqrt64(uint64_t x);        /* floor(sqrt(x)) */
uint32_t sqrt_q16(uint32_t x_q16);   /* sqrt of an unsigned Q16.16 value, as Q16.16, rounded down */
```

## Constraints
- No floating point, no division in the loop. The digit-by-digit (bitwise) method is ideal: it
  determines one result bit per iteration with only shifts, adds and compares.
- Exact for every input: `r * r <= x < (r + 1) * (r + 1)`.

**Expected complexity:** O(number of bits).

## Follow-ups
- Why does `sqrt_q16` need a 64-bit intermediate? (`sqrt(x / 2^16) * 2^16 = sqrt(x * 2^16)`.)
- How does Newton's method compare? What's its starting guess problem?

<details><summary>Hint 1</summary>

Bitwise method: start `bit` at the highest power of four <= x (`1u << 30` for 32-bit). For each
step: if `x >= res + bit`, then `x -= res + bit; res = (res >> 1) + bit;` else `res >>= 1;`. Then
`bit >>= 2`.
</details>
<details><summary>Hint 2</summary>

`isqrt64` is the same with `1ull << 62` as the starting bit.
</details>
<details><summary>Hint 3</summary>

`sqrt_q16(x) = isqrt64((uint64_t)x << 16)`: the result has 16 fraction bits, and it fits in 32 bits
because `sqrt(2^48) = 2^24`.
</details>
