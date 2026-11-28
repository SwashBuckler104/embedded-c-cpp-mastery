# 09 · Interview · Read and write bit fields across byte boundaries

**Type:** implement · **Time:** 30-40 min

Packed protocols (CAN signals, sensor frames, video headers, compressed telemetry) put fields
at arbitrary *bit* offsets, crossing byte boundaries. Implement an MSB-first ("network order")
bit reader and writer over a byte buffer.

```
buf:     [ 1011 0110 ][ 0101 1100 ]
bit no.:   0123 4567    8 9 ...       bit 0 = MSB of byte 0
get_bits(buf, 3, 7) -> bits 3..9 = 1 0110 01 = 0x59
```

```c
/* Return `nbits` (0..32) bits starting at bit `bit_off`, MSB-first. */
uint32_t get_bits(const uint8_t *buf, size_t bit_off, unsigned nbits);
/* Write the low `nbits` of value at bit_off, MSB-first, leaving other bits unchanged. */
void put_bits(uint8_t *buf, size_t bit_off, unsigned nbits, uint32_t value);
```

## Constraints
- Touch only the bytes that contain the field (the test puts guard bytes around the buffer
  and runs under ASan).
- `nbits == 0` returns 0 and writes nothing. `nbits == 32` works.
- O(nbits) is fine. O(bytes touched) is better.

<details><summary>Hint 1</summary>

Bit-at-a-time is the safe first version: for each bit `i`, the byte is `(bit_off + i) / 8` and
the bit within it is `7 - ((bit_off + i) % 8)`.
</details>
<details><summary>Hint 2</summary>

Build the result with `r = (r << 1) | bit`. A 32-bit field shifts `r` exactly 32 times in total,
starting from 0, so there's no UB.
</details>
<details><summary>Hint 3</summary>

Byte-at-a-time: take as many bits as remain in the current byte (`8 - off % 8`, capped at the
bits still needed), mask them out, append, and move to the next byte.
</details>

## Follow-ups
- How does an Intel-order (little-endian) CAN signal differ from this Motorola-order one?
- Where would `memcpy` + `bswap` + shift beat this? What does it cost in buffer slack?
