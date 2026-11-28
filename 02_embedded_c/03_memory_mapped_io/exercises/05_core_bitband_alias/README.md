# 05 · Core · Bit-band alias addresses

**Type:** implement · **Time:** 20 min

Cortex-M3 and M4 map every bit of two 1 MB regions to its own 32-bit word in an alias region.
Writing 0 or 1 to the alias word clears or sets that one bit atomically, with no read-modify-write
visible to software and no interrupt masking.

```
 bit-band region                       alias region
 SRAM        0x20000000..0x200FFFFF -> 0x22000000..0x23FFFFFF
 peripheral  0x40000000..0x400FFFFF -> 0x42000000..0x43FFFFFF
 alias = alias_base + byte_offset * 32 + bit * 4
```

```c
/* Alias word address for bit `bit` (0-31) of the 32-bit word at `word_addr`.
 * Returns false if word_addr isn't 4-byte aligned, the bit is out of range, or
 * the word isn't in one of the two bit-band regions. */
bool bitband_alias(uint32_t word_addr, unsigned bit, uint32_t *alias);

/* The reverse: from an alias address back to the word address and bit number.
 * Returns false for addresses outside the alias regions or not 4-byte aligned. */
bool bitband_target(uint32_t alias, uint32_t *word_addr, unsigned *bit);
```

Note that the formula uses the **byte** offset. Bit `n` of the word at `A` lives in byte
`A + n / 8`, at bit `n % 8` of that byte.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Turn (word address, bit 0-31) into (byte address, bit 0-7) first: `byte = word_addr + bit / 8`,
`bit_in_byte = bit % 8`. Then apply the formula with `byte - region_base`.
</details>
<details><summary>Hint 2</summary>

For the reverse: `offset = alias - alias_base`, `byte_offset = offset / 32`,
`bit_in_byte = (offset % 32) / 4`. Then convert back to a word address and a 0-31 bit number.
</details>
<details><summary>Hint 3</summary>

Region checks: `addr - 0x20000000u < 0x00100000u` (unsigned arithmetic makes this a single
comparison).
</details>
