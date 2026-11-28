# 05 · Core · Find the bug: the filter that is half as loud

**Type:** find the bug · **Time:** 15 min

An audio-rate first-order low-pass filter in Q15, as used for smoothing a current-sense signal:

```c
int16_t q15_mul(int16_t a, int16_t b);                  /* Q15 x Q15 -> Q15 */
int16_t lowpass_q15(int16_t *state, int16_t x, int16_t alpha);   /* y += alpha * (x - y) */
```

With `alpha = 1.0` (well, 0x7FFF) the output should follow the input almost exactly. It settles at
about **half** the input. And when the input swings fully negative, the output occasionally
flips to a large positive value. Find both bugs in [`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

A Q15 x Q15 product has 30 fraction bits. How far must it be shifted to get back to 15?
</details>
<details><summary>Hint 2</summary>

`-1.0 * -1.0 = +1.0`, which doesn't fit in Q15. And `x - y` for two Q15 values can be as large as
±2.0: it needs 17 bits before it's scaled.
</details>
<details><summary>Hint 3</summary>

Shift by 15 (with rounding), compute the difference in `int32_t`, and saturate every result that is
narrowed back to `int16_t`.
</details>
