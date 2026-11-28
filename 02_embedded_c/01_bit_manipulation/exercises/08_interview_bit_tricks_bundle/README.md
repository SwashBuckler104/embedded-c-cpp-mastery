# 08 · Interview · The bit-trick round

**Type:** implement · **Time:** 25-30 min

Four rapid-fire questions from a typical embedded interview. Each is short. The follow-ups
are where interviewers dig.

```c
bool     is_pow2(uint32_t x);                       /* exactly one bit set */
/* Swap two values with XOR, no temporary. Must also work when a == b (same object). */
void     swap_xor(uint32_t *a, uint32_t *b);
/* Sign-extend the low `bits` bits of v (1 <= bits <= 32) to int32_t.
 * Example: a 12-bit ADC two's-complement reading 0xFFE -> -2. */
int32_t  sign_extend(uint32_t v, unsigned bits);
/* Round x up to a multiple of 8 without +, -, *, / or %. */
uint32_t round_up8(uint32_t x);  /* x <= 0xFFFFFFF8 */
```

## Constraints
- No builtins, no branches in `is_pow2`, and no implementation-defined behaviour in
  `sign_extend`. (Right-shifting a negative value and converting an out-of-range unsigned
  value to signed are both implementation-defined.)
- `round_up8` may only use bitwise operators and comparisons. That rules out the usual
  `(x + 7) & ~7`.

<details><summary>Hint 1</summary>

`is_pow2`: `x && !(x & (x - 1))`. Is that branch-free? (`&&` short-circuits; `(x != 0) & ...`
doesn't.)
</details>
<details><summary>Hint 2</summary>

`swap_xor` with `a == b`: the first XOR zeroes the shared value. Check `a != b` first.
</details>
<details><summary>Hint 3</summary>

`sign_extend`: mask to `bits`, flip the sign bit `m = 1u << (bits - 1)`, and compute
`(int32_t)(v ^ m) - (int32_t)m` when `bits < 32`. Think about why that's in range. Handle
`bits == 32` separately: a plain `memcpy` into an `int32_t` is defined. For `round_up8`, if
any of the low 3 bits is set, clear them and add 8, where "add 8" is done with XOR and carry
propagation, or by noticing it's an increment of `x >> 3`.
</details>

## Follow-ups
- Why is XOR swap slower than a temporary on modern CPUs? (It creates a serial dependency
  chain, and register renaming makes a temporary free.)
- When can the compiler prove `a != b`? (`restrict`.)
- What does `(int32_t)0xFFFFFFFFu` give on GCC, and is that portable C?
