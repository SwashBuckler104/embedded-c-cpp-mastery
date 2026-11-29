# 03 · Core · A table-driven, streaming CRC-16

**Type:** implement · **Time:** 30 min

The bitwise CRC loop costs 8 iterations per byte. A 256-entry table, the CRC of each possible
leading byte, turns that into one lookup per byte, which matters at megabit link rates. Real
receivers also see data in pieces (DMA blocks, UART bursts), so the CRC must be computable
incrementally.

CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF, MSB-first (not reflected), no final
XOR. Check value: `"123456789"` gives 0x29B1.

```c
#define CRC16_INIT 0xFFFFu

/* Reference: one bit at a time. */
uint16_t crc16_bitwise(const uint8_t *p, size_t n);

/* table[i] = the CRC register after shifting the byte i through it, starting from 0 */
void crc16_table_build(uint16_t table[256]);

/* Continue a CRC over n more bytes. Start with CRC16_INIT; the CRC of a message is the same
 * however it is split into calls. */
uint16_t crc16_update(const uint16_t table[256], uint16_t crc, const uint8_t *p, size_t n);
```

**Expected complexity:** `crc16_update` is O(n) with one table lookup per byte; the table costs
512 bytes (put it in flash as a `const` array on a real target, generated once by this function or
a script).

```sh
ctest --preset debug -L exercise -R crc16_table --output-on-failure
```

<details><summary>Hint 1</summary>

A table entry is the bitwise algorithm run on a single byte with the register starting at 0:
`c = i << 8`, then 8 rounds of "shift left, XOR the polynomial if the top bit was set".
</details>
<details><summary>Hint 2</summary>

The byte update: `crc = (crc << 8) ^ table[(crc >> 8) ^ byte]`, truncated to 16 bits.
</details>
