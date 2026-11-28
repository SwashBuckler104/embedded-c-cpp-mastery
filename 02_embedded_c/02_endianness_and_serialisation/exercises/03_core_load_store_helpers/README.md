# 03 · Core · Endian-explicit load and store helpers

**Type:** implement · **Time:** 20 min

Every protocol driver needs a small, boring and **correct** set of helpers to read and write
multi-byte fields at any offset in a byte buffer, in a stated byte order, regardless of the
host's order or the buffer's alignment.

```c
uint16_t load_le16(const uint8_t *p);   uint16_t load_be16(const uint8_t *p);
uint32_t load_le32(const uint8_t *p);   uint32_t load_be32(const uint8_t *p);
void store_le16(uint8_t *p, uint16_t v); void store_be16(uint8_t *p, uint16_t v);
void store_le32(uint8_t *p, uint32_t v); void store_be32(uint8_t *p, uint32_t v);
```

## Constraints
- Byte-by-byte with shifts. No pointer casts to wider types (misaligned and an aliasing
  violation) and no host-endianness checks.
- Must work at odd addresses (the test uses offsets 0..7 in a heap buffer under ASan+UBSan).

<details><summary>Hint 1</summary>

`load_be32`: `((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]`.
Without the casts, `p[0] << 24` is done in `int` and overflows for bytes ≥ 0x80 (UB).
</details>
<details><summary>Hint 2</summary>

`store_le32`: `p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); ...`.
</details>
<details><summary>Hint 3</summary>

The compiler turns these into a single (possibly byte-swapped) load where the CPU allows
unaligned access. Check it with `-O2 -S`.
</details>
