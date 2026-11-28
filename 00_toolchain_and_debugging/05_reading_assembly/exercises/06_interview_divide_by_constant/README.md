# 06 · Interview · Divide by a constant without dividing

**Type:** implement · **Time:** 25-35 min

"Why does `x / 10` compile to `imul` with `0xCCCCCCCD` and a shift?" Integer division is slow
(20-40 cycles on many cores, and Cortex-M0 has no divider at all), so compilers replace division
by a constant with a multiply by a scaled reciprocal. Do it by hand, with **no `/` or `%`
operators** in your file:

```c
uint32_t div10_u32(uint32_t x);    /* exact x / 10 for every 32-bit x */
uint32_t mod10_u32(uint32_t x);    /* exact x % 10 */
uint16_t div1000_u16(uint16_t x);  /* exact x / 1000 for every 16-bit x, using only 32-bit arithmetic */
```

Then compare with what GCC does:

```sh
echo 'unsigned d(unsigned x){return x/10;}' | gcc -O2 -S -x c - -o - | grep -A4 'd:'
#   movl %edi, %eax
#   movl $3435973837, %edx     <- 0xCCCCCCCD
#   imulq %rdx, %rax
#   shrq $35, %rax
```

## Follow-ups
- Why does the reciprocal need one more bit of precision than the result?
- How do you verify a magic constant is exact for *every* input without testing 2^32 values?
- Where does this matter on a Cortex-M? (Printing numbers with no hardware divide on an M0,
  converting ADC counts in an ISR.)

<details><summary>Hint 1</summary>

`x / d == floor(x * m / 2^k)` when `m = ceil(2^k / d)` and `k` is large enough that the rounding
error `m * d - 2^k` times `x` stays below `2^k`. Use a 64-bit product for 32-bit `x`.
</details>
<details><summary>Hint 2</summary>

For `d = 10`, `k = 35` works: `m = ceil(2^35 / 10) = 3435973837 = 0xCCCCCCCD`.
</details>
<details><summary>Hint 3</summary>

`mod10 = x - div10(x) * 10`. For `div1000_u16`, a direct `m = ceil(2^26 / 1000) = 67109` is exact,
but `65535 * 67109` overflows 32 bits. Divide by 8 first (a shift): `x / 1000 == (x >> 3) / 125`,
and `x >> 3 <= 8191` leaves room for a 20-bit shift.
</details>
