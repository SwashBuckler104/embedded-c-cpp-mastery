# 08 · Interview · Quiz: fixed point

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | A Q15 value can represent exactly +1.0. |
| 2 | Adding two Q16.16 numbers needs no shift. |
| 3 | Multiplying two Q15 numbers gives a result with 30 fraction bits. |
| 4 | Fixed point has the same absolute resolution across its whole range; floating point doesn't. |
| 5 | Truncating (shifting right without rounding) introduces a bias of about half an LSB toward minus infinity. |
| 6 | Wrapping on overflow is usually acceptable for audio and control signals. |
| 7 | A multiply-accumulate loop over many products needs guard bits (a wider accumulator) to avoid overflow. |
| 8 | Right-shifting a negative signed integer is guaranteed by the C standard to be an arithmetic shift. |
| 9 | A Cortex-M4 has DSP instructions for saturating arithmetic (such as `QADD` and `SSAT`). |
| 10 | Q8.8 can represent 200.0. |
| 11 | Using a binary angle (65536 = one turn) makes angle wraparound free with unsigned arithmetic. |
| 12 | Converting an out-of-range float to an integer type is undefined behaviour in C. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

Q15's range is [-1, 1 - 2^-15]. Q8.8 as `int16_t` covers [-128, 128).
</details>
<details><summary>Hint 2</summary>

C leaves the right shift of a negative value implementation-defined (even C23). GCC and Clang
document it as arithmetic.
</details>
<details><summary>Hint 3</summary>

Signals saturate: a motor command that wraps from +max to -max is a crash, not a rounding error.
</details>
