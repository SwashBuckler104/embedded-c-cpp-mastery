# 06 · Core · Reverse the bits of a word

**Type:** implement · **Time:** 20 min

Bit reversal comes up when a peripheral shifts LSB-first but the protocol is MSB-first (or the
other way round), in reflected CRCs, and in FFT index permutation. Implement three versions.

```c
uint8_t  reverse8_table(uint8_t x);  /* using a 16-entry nibble table */
uint32_t reverse32_loop(uint32_t x); /* one bit per iteration */
uint32_t reverse32_swap(uint32_t x); /* O(log n): swap halves, then quarters, ... */
```

## Constraints
- No builtins. (`__builtin_bitreverse32` exists in Clang only, and Cortex-M3+ has `RBIT`.)
- `reverse32_swap` uses five mask-and-shift steps, with no loops.

<details><summary>Hint 1</summary>

Nibble table: `rev4[16] = {0x0, 0x8, 0x4, 0xC, ...}`. Reverse each nibble of the byte and swap
the two nibbles.
</details>
<details><summary>Hint 2</summary>

Swap adjacent bits: `((x >> 1) & 0x55555555) | ((x & 0x55555555) << 1)`. Then pairs with
`0x33333333`, nibbles with `0x0F0F0F0F`, bytes with `0x00FF00FF`, and finally the 16-bit halves.
</details>
<details><summary>Hint 3</summary>

`reverse32_loop`: shift the result left, OR in `x & 1`, shift `x` right, 32 times.
</details>
