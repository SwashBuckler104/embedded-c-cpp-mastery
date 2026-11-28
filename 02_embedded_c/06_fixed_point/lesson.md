# Fixed-point arithmetic: Q formats, rounding, saturation

## 1. Why it matters

Many MCUs have no FPU (Cortex-M0/M0+/M3), or only a single-precision one (M4F), and DSP cores
and accelerators often favour integer arithmetic for throughput and determinism. Motor control,
digital filters, sensor fusion and audio therefore run in fixed point: integers that stand for
fractions. Done carelessly, it gives filters that are half as loud, controllers that wind up, and
signals that wrap from full positive to full negative.

## 2. Mental model

A fixed-point number is an integer `raw` with an implied scale: `value = raw / 2^f`. The *format*
lives in your head (and should live in names and types), not in the bits.

```
 Q15 (int16_t):    s . f f f f f f f f f f f f f f f      value = raw / 2^15   range [-1, 1)
 Q8.8 (int16_t):   s i i i i i i i . f f f f f f f f      value = raw / 2^8    range [-128, 128)
 Q16.16 (int32_t): s i(15) . f(16)                        value = raw / 2^16   range [-32768, 32768)

 add/sub:   Qa.b + Qa.b = Qa.b                (same format: plain integer add, watch overflow)
 multiply:  Qa.b * Qc.d = Q(a+c).(b+d)        (bits add up: use a wider intermediate, then shift)
            Q15 * Q15 = Q30 in 32 bits  ->  (p + 2^14) >> 15  ->  saturate to Q15
 divide:    (Qa.b << d) / Qc.d = Qa.b         (pre-scale the dividend)
```

Unlike floating point, the resolution is the same everywhere in the range (a fixed absolute step),
which makes error analysis simple, but the range is small, so you must plan for overflow.

## 3. Core concepts

### 3.1 Choosing a format
Pick the integer bits from the largest value the quantity can take (with margin), and give the rest
to the fraction. A duty cycle in [-1, 1) is Q15. A speed up to ±3000 rpm with 0.01 rpm resolution
needs 12 integer bits and 7 fraction bits. Q16.16 is a convenient general-purpose format on 32-bit
cores ([examples/q_formats.c](examples/q_formats.c)). Put the format in the name: `speed_q8`,
`gain_q15`. Exercise 01's line 9 shows what happens when two formats are added raw.

### 3.2 Multiplication and division
The product of two `n`-bit numbers needs `2n` bits, so compute in the next wider type (`int32_t` for
Q15, `int64_t` for Q16.16), then shift back by the fraction bits (exercises 03 and 05). Division
pre-shifts the dividend left by the divisor's fraction bits, again in a wider type.

### 3.3 Rounding
Shifting right truncates toward minus infinity, a systematic bias of half an LSB that accumulates
in filters and integrators. Add half an LSB first: `(p + (1 << (f - 1))) >> f`
([examples/rounding_and_saturation.c](examples/rounding_and_saturation.c)). Right-shifting a
negative value is implementation-defined in C, though GCC and Clang shift arithmetically. Code that
must be strictly portable divides, or works on magnitudes.

### 3.4 Saturation
On overflow, a signal must clip, not wrap: +0.999 plus a little becomes +0.999, not -1.0. Saturate
every narrowing (`int32_t` back to `int16_t`). Note that `-1.0 * -1.0 = +1.0` doesn't fit in Q15.
Cortex-M4 has saturating instructions (`QADD`, `SSAT`, `SMLAD`), and CMSIS-DSP uses them. Accumulators
for multiply-accumulate loops need **guard bits**: 32 products of Q30 overflow 32 bits, so DSPs
use 40-bit accumulators, and on an M4 you use 64-bit `SMLALD`.

### 3.5 Control loops in fixed point
A PI controller in Q16.16 needs the error in a wider type (a difference of two Q16.16 values can
overflow), rounded products, an **integrator clamped to the actuator range** (anti-windup), and an
output clamp (exercise 04). Without the clamp, a stalled motor winds the integrator to hundreds,
and the loop overshoots for seconds after the load frees.

### 3.6 Functions: tables and integer algorithms
Trigonometry for field-oriented motor control uses a **binary angle** (`uint16_t`, 65536 = one
turn, so wraparound is free), a quarter-wave table, symmetry and linear interpolation: within
4 LSB of the true Q15 value with a 65-entry table (exercise 06). Square roots use the bitwise
digit-by-digit method, exact and division-free (exercise 07).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| shifting a Q15 product by 16 instead of 15 | every result halved (exercise 05) |
| product computed in the same width as the operands | silent overflow before the shift |
| truncation instead of rounding in a filter or integrator | DC bias, slow drift |
| no saturation when narrowing | wrap from +max to -max |
| `x - y` of two Q15 values stored in `int16_t` | overflow: the difference needs 17 bits |
| mixing formats in one expression | values off by a power of two |
| accumulator without guard bits | overflow in long sums |
| converting an out-of-range float to an integer | undefined behaviour (UBSan `float-cast-overflow`) |
| integrator without anti-windup | long overshoot after saturation |
| relying on `>>` of negative values in "portable" code | implementation-defined |

## 5. MISRA / CERT lens

- **MISRA C:2012** essential-type rules (10.x) forbid the implicit widening and narrowing that
  fixed-point code is full of, and require casts to be explicit and to an appropriate type
  (10.8 on composite expressions, the classic case of casting a product to a wider type *after* it
  has already overflowed). Rule 12.2 requires shift counts to be within the operand's width.
- MISRA also treats the right shift of negative values as implementation-defined behaviour that
  must be documented, which is why safety code often wraps it in a reviewed helper.
- **CERT C:** INT32-C (signed operations must not overflow), INT34-C (shift counts in range),
  FLP34-C (float-to-integer conversions must be in range).

## 6. Interview questions

1. What is Q15? How do you multiply two Q15 numbers?
   <details><summary>Answer</summary>

   A signed 16-bit value with 15 fraction bits, representing [-1, 1 - 2^-15]. Multiply into 32 bits
   (giving Q30), add `1 << 14` to round, shift right by 15, and saturate. The `-1 * -1` case gives
   +1.0, which must clip to 0x7FFF.
   </details>
2. Why use fixed point instead of float?
   <details><summary>Answer</summary>

   On cores without an FPU, software float is 10-100x slower. Fixed point gives deterministic
   timing, exact and reproducible results (no FPU-dependent rounding), smaller code, and integer SIMD
   or DSP instructions. The costs are limited range, manual scaling, and the need to handle
   overflow.
   </details>
3. How do you pick a Q format for a signal?
   <details><summary>Answer</summary>

   From its maximum magnitude (integer bits, with margin) and the required resolution (fraction
   bits), within the storage width. Check intermediate results too: products and sums need more
   range, which is where wider intermediates and guard bits come in.
   </details>
4. What is saturation arithmetic, and why does it matter?
   <details><summary>Answer</summary>

   Results that exceed the range clip to the maximum or minimum instead of wrapping. For physical
   signals a wrap is a catastrophic error (full forward becomes full reverse), while a clip is a
   small, bounded one. DSPs and the Cortex-M4 provide saturating instructions for this reason.
   </details>
5. What is integrator windup, and how do you prevent it?
   <details><summary>Answer</summary>

   When the actuator saturates, the error persists and the integrator keeps accumulating far beyond
   anything the actuator can deliver. When the error reverses, the integrator takes a long time to
   unwind, causing big overshoot. Prevent it by clamping the integrator to the actuator range,
   conditional integration (stop integrating while saturated), or back-calculation.
   </details>
6. How would you compute `sin` for a motor control loop on a Cortex-M0?
   <details><summary>Answer</summary>

   Use a binary angle (`uint16_t` where 65536 is one turn), a quarter-wave lookup table in Q15,
   quadrant symmetry, and linear interpolation between entries. That's a few dozen cycles, accurate
   to a few LSB, with no floating point and no division.
   </details>
7. How do you compute an integer square root without floating point?
   <details><summary>Answer</summary>

   The bitwise (digit-by-digit) method: test one result bit per iteration from the top, using only
   shifts, adds and compares, giving `floor(sqrt(x))` exactly in 16 iterations for 32-bit input.
   Newton's method also works, but needs a division per step and a good initial guess.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Q-format values](exercises/01_warmup_predict_q_values/README.md) |
| 02 | warm-up | implement | [Convert between float and fixed point safely](exercises/02_warmup_conversions/README.md) |
| 03 | core | implement | [Q16.16 multiply and divide](exercises/03_core_q16_mul_div/README.md) |
| 04 | core | implement | [A fixed-point PI controller with anti-windup](exercises/04_core_pi_controller/README.md) |
| 05 | core | find the bug | [The filter that is half as loud](exercises/05_core_find_bug_q15_filter/README.md) |
| 06 | core | implement | [Sine and cosine from a quarter-wave table](exercises/06_core_sine_table/README.md) |
| 07 | interview | implement | [Integer square root, and a Q16.16 square root](exercises/07_interview_integer_sqrt/README.md) |
| 08 | interview | quiz | [Fixed point](exercises/08_interview_fixed_point_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R fixed_point --output-on-failure
```

## 8. Further reading

- Richard G. Lyons, *Understanding Digital Signal Processing*, 3rd ed. (Prentice Hall, 2010): the
  material on binary number formats, fixed-point quantisation and overflow.
- Christopher Kormanyos, *Real-Time C++*, 4th ed. (Springer, 2021): the chapter on fixed-point
  arithmetic, with a templated fixed-point type.
- Arm, *CMSIS-DSP* documentation (free): the q15/q31 conventions, saturation behaviour and the
  fixed-point filter and math functions.
- Henry S. Warren, *Hacker's Delight*, 2nd ed. (Addison-Wesley, 2012): chapter 11, "Some Elementary
  Functions" (integer square root).
- Karl J. Åström and Richard M. Murray, *Feedback Systems* (Princeton University Press, free online):
  the chapter on PID control, including integrator windup and anti-windup.
