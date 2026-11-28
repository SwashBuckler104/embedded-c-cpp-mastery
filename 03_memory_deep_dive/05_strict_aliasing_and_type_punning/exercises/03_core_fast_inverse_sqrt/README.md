# 03 · Core · The famous inverse square root, without UB

**Type:** implement · **Time:** 15-20 min

Normalising vectors (IMU quaternions, surface normals, unit direction vectors in planners)
needs `1/sqrt(x)`. A well-known trick from 1990s game engines reinterprets the float's bits as
an integer, subtracts it from a magic constant to get a good first guess, and refines with one
Newton-Raphson step. The original code read the bits with a pointer cast: undefined behaviour
that modern compilers can break. Write it correctly.

```c
/* Approximate 1/sqrt(x) for x > 0: bit-level initial guess, then `iterations`
 * Newton steps y = y * (1.5f - 0.5f * x * y * y). */
float fast_rsqrt(float x, int iterations);
```

Algorithm:
1. `i = bits(x)`
2. `i = 0x5F3759DF - (i >> 1)`
3. `y = float_from_bits(i)`
4. repeat `iterations` times: `y = y * (1.5f - 0.5f * x * y * y)`

## Constraints
- Bit reinterpretation through `memcpy` only.
- Relative error below 0.2% after one iteration and below 1e-5 after three (the test checks
  against `1.0f / sqrtf(x)` over 1e-6 to 1e6).

<details><summary>Hint 1</summary>

Write two tiny helpers, `bits_of(float)` and `float_of(uint32_t)`, using `memcpy`.
</details>
<details><summary>Hint 2</summary>

`i >> 1` must be on an *unsigned* integer: the bits of a positive float are below 2^31, but keep
the types honest.
</details>
<details><summary>Hint 3</summary>

Why does it work? A float's bit pattern is roughly a scaled, offset log2 of its value. Halving
and negating the log gives log2 of 1/sqrt(x), and the constant restores the offset.
</details>

## Follow-ups
- Is it still worth it? (Most FPUs, including the Cortex-M4F's, have fast `VSQRT`/`VDIV`, and
  SSE has `rsqrtss`. On an FPU-less M0 it can still win.)
- Why can the pointer-cast version silently return a wrong value under `-O2`?
