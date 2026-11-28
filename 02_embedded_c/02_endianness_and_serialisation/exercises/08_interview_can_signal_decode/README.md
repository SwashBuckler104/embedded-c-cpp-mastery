# 08 · Interview · Decode CAN signals in Intel and Motorola byte order

**Type:** implement · **Time:** 30-40 min

A CAN database (DBC file) describes each signal in an 8-byte frame by **start bit**,
**length** and **byte order**. Bits are numbered LSB-first within each byte: bit 0 is the LSB of
byte 0, bit 7 its MSB, bit 8 the LSB of byte 1, and so on.

- **Intel (little-endian):** `start_bit` is the signal's **LSB**. The signal continues to
  higher bit numbers, so it's simply the frame read as a little-endian 64-bit integer,
  shifted right by `start_bit`.
- **Motorola (big-endian), DBC convention:** `start_bit` is the signal's **MSB**. The signal
  continues to *lower* bit numbers within that byte. After bit 0 of a byte it continues at
  bit 7 of the *next* byte (bit number + 15).

```
Motorola, start_bit = 3, length = 8:
 byte 0: 7 6 5 4 [3 2 1 0]     -> signal bits 7..4 (MSB first)
 byte 1:[7 6 5 4] 3 2 1 0      -> signal bits 3..0
```

```c
/* length 1..64; the signal lies entirely within data[0..7]. */
uint64_t can_get_intel(const uint8_t data[8], unsigned start_bit, unsigned length);
uint64_t can_get_motorola(const uint8_t data[8], unsigned start_bit, unsigned length);
/* Interpret the low `length` bits of raw as two's complement. */
int64_t  can_to_signed(uint64_t raw, unsigned length);
```

## Constraints
- No reading past `data[7]`. `length == 64` must work (careful with `1ull << 64`).
- `can_to_signed` without implementation-defined conversions.

<details><summary>Hint 1</summary>

Intel: assemble `uint64_t frame` from the 8 bytes little-endian, then shift and mask. The mask
for `length == 64` is all ones.
</details>
<details><summary>Hint 2</summary>

Motorola, bit by bit: `pos = start_bit`. For each of `length` bits, append bit `pos` to the
result, then step: if `pos % 8 == 0`, `pos += 15`, otherwise `pos -= 1`.
</details>
<details><summary>Hint 3</summary>

`can_to_signed`: with `m = 1ull << (length - 1)`, if the sign bit is clear return the value,
otherwise return `-(int64_t)(~raw & mask) - 1`. Each step stays in range.
</details>

## Follow-ups
- Why do DBC tools disagree on what "start bit" means for Motorola signals?
- Apply scale and offset: `physical = raw * factor + offset`. What changes in fixed point?
