# 04 · Core · Count set bits and compute parity

**Type:** implement · **Time:** 15-20 min

Population count shows up in error-flag summaries, Hamming distance between CRC words, and
counting active channels. Parity protects UART frames and register bus transfers. Implement
both **without** compiler builtins, then compare your versions against the builtins in the
test.

```c
unsigned popcount_loop(uint32_t x);    /* Kernighan: one iteration per set bit */
unsigned popcount_swar(uint32_t x);    /* branch-free "SIMD within a register" */
unsigned parity32(uint32_t x);         /* 1 if an odd number of bits are set */
unsigned hamming_distance(uint32_t a, uint32_t b);
```

## Constraints
- No `__builtin_*` and no lookup tables larger than 16 entries.
- `popcount_swar` must contain no loops or branches.

<details><summary>Hint 1</summary>

Kernighan's loop: `while (x) { x &= x - 1; n++; }`. Each step clears the lowest set bit.
</details>
<details><summary>Hint 2</summary>

SWAR: add adjacent 1-bit fields into 2-bit fields with `x - ((x >> 1) & 0x55555555)`. Then go
to 4-bit fields with the `0x33333333` mask, then bytes with `0x0F0F0F0F`. A multiply by
`0x01010101` then sums the bytes into the top byte.
</details>
<details><summary>Hint 3</summary>

Parity: fold the word onto itself with XOR. `x ^= x >> 16; x ^= x >> 8; ...` until one bit
remains. Hamming distance is `popcount(a ^ b)`.
</details>

## Follow-ups
- Which version is fastest on a Cortex-M0 (no `CLZ`, single-cycle multiply optional)? On a
  core with a `POPCNT` or `VCNT` instruction?
- How would you popcount a 1 KB bitmap fast?
