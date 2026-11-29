# 05 · Core · Pack and unpack CAN signals (Intel and Motorola bit order)

**Type:** implement · **Time:** 30-40 min

A classic CAN frame carries up to 8 data bytes. A signal database (a DBC file) describes each
signal by a start bit, a length and a byte order, and tools generate the packing code from it.
Writing that code by hand is a classic task, and the Motorola order is where it goes wrong.

Bits are numbered `byte * 8 + bit`, with bit 0 the least significant bit of a byte.

```
 Intel (little-endian): start = the LSB; following bits count UP through the frame.
     start 4, length 12, value 0xABC:   byte 0 = C0  (bits 4..7 = 0xC)   byte 1 = AB

 Motorola (big-endian): start = the MSB; toward the LSB, go down within a byte and,
     after bit 0 of a byte, continue at bit 7 of the NEXT byte.
     start 3, length 12, value 0xABC:   byte 0 = 0A  (bits 3..0 = 0xA)   byte 1 = BC

     byte:     0                         1
     bit:      7  6  5  4  3  2  1  0    7  6  5  4  3  2  1  0
     Motorola:             MSB ───────►  ──────────────────────► LSB
```

```c
typedef struct {
    uint8_t start;   /* DBC start bit, 0..63 */
    uint8_t length;  /* 1..64 */
    bool big_endian; /* true: Motorola */
    bool is_signed;  /* two's complement */
} can_signal_t;

/* The raw value, sign-extended if is_signed. */
int64_t can_get(const uint8_t data[8], const can_signal_t *s);

/* Store the low `length` bits of value; every other bit of data is left as it was. */
void can_set(uint8_t data[8], const can_signal_t *s, int64_t value);
```

The physical value is then `raw * factor + offset` from the DBC (for example 0.1 km/h per bit).
Do that in the caller, in fixed point if the target has no FPU.

```sh
ctest --preset debug -L exercise -R can_signals --output-on-failure
```

<details><summary>Hint 1</summary>

Walk the signal one bit at a time from its MSB, so both orders share the code that moves bits:
Intel's MSB is at `start + length - 1` and the next position is `pos - 1`; Motorola's MSB is at
`start` and the next position is `pos % 8 == 0 ? pos + 15 : pos - 1`.
</details>
<details><summary>Hint 2</summary>

Sign-extend a `length`-bit value: if bit `length - 1` is set and `length < 64`, subtract
`1 << length` (in `int64_t`, after the bits are assembled in `uint64_t`).
</details>
