# 06 · Core · Sine and cosine from a quarter-wave table

**Type:** implement · **Time:** 30 min

Field-oriented motor control computes `sin` and `cos` of the rotor angle every PWM period, at
10-40 kHz, often on cores without an FPU. The standard solution is a small table plus symmetry plus
linear interpolation, on a **binary angle**: a `uint16_t` where 65536 is one full turn, so angles
wrap for free with unsigned arithmetic.

The test provides `kSinQuarter[65]`: `sin(i * 90° / 64)` in Q15 for `i = 0..64` (the last entry is
32767, since +1.0 doesn't fit).

```
 angle (uint16_t):  [qq | iiiiii | ffffffff]
                     |    |        └ 8-bit fraction between table entries (interpolation weight)
                     |    └ 6-bit index into the quarter table
                     └ quadrant 0..3

 quadrant 0: sin =  table[i]           (rising)
 quadrant 1: sin =  table[64 - i]      (falling: mirror)
 quadrant 2: sin = -table[i]
 quadrant 3: sin = -table[64 - i]
```

```c
extern const int16_t kSinQuarter[65];
int16_t sin_q15(uint16_t angle);
int16_t cos_q15(uint16_t angle);   /* sin(angle + quarter turn) */
```

The result must be within 4 LSB of `round(32768 * sin(angle))` (saturated to 32767) for every
angle. The test checks all 65536.

**Expected complexity:** O(1), no floating point.

<details><summary>Hint 1</summary>

Interpolate in the *first-quadrant* coordinate: for quadrants 1 and 3, mirror the 14-bit
in-quadrant position (`16384 - pos`) before splitting it into index and fraction.
</details>
<details><summary>Hint 2</summary>

With `pos` in 0..16384: `i = pos >> 8`, `f = pos & 0xFF`, and
`v = t[i] + (((t[i + 1] - t[i]) * f + 128) >> 8)` (for `i == 64` there's no next entry: use `t[64]`).
</details>
<details><summary>Hint 3</summary>

`cos_q15(a)` is `sin_q15((uint16_t)(a + 16384))`. The wrap is exactly what binary angles are for.
</details>
