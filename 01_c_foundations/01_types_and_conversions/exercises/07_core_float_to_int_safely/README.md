# 07 · Core · Convert a float to an integer safely

**Type:** implement · **Time:** 20-30 min

A motor driver takes a speed command in RPM as a `float` from a higher-level planner and must
pass it to a timer peripheral as an `int16_t`. Converting a `float` to an integer type whose
range cannot hold the (truncated) value is **undefined behaviour** in C, not "wraps" or
"saturates". On x86, an out-of-range `cvttss2si` returns `INT_MIN`. On ARM, `VCVT` saturates.
On a NaN, anything can happen. A planner bug that sends `1e9` or `NaN` must not turn into a
random motor command.

```c
typedef enum { CONV_OK, CONV_CLAMPED, CONV_NAN } conv_status_t;

/* Round to nearest (halves away from zero), clamp to [INT16_MIN, INT16_MAX].
 * NaN gives 0 and CONV_NAN. Out of range gives the nearest limit and CONV_CLAMPED. */
conv_status_t float_to_i16(float in, int16_t *out);
```

## Constraints
- Never perform a conversion that is out of range (UBSan's `float-cast-overflow` check is on).
- Use `<math.h>` (`isnan`, `roundf`) as you like.
- Infinities clamp like any other out-of-range value.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Do every range check in floating point, *before* the cast. `NaN` compares false with
everything, so check it first with `isnan`.
</details>
<details><summary>Hint 2</summary>

Round first, then compare: `roundf(32767.4f)` is 32767 (OK), `roundf(32767.6f)` is 32768
(clamp). Every `int16_t` value is exactly representable in a `float`, so the comparison
against `32767.0f` is exact.
</details>
<details><summary>Hint 3</summary>

For 32-bit targets the same function for `int32_t` is harder: `(float)INT32_MAX` rounds up to
2^31, which is *not* representable in `int32_t`. Compare with `>= 2147483648.0f` instead of
`> INT32_MAX`.
</details>
