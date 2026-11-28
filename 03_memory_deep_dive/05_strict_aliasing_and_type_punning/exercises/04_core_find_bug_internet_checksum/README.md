# 04 · Core · Find the bug: the Internet checksum that casts its buffer

**Type:** find the bug · **Time:** 20 min

The Internet checksum (RFC 1071: IPv4 headers, UDP, ICMP) is the ones'-complement of the
ones'-complement sum of the data as **big-endian 16-bit words**. An odd trailing byte is padded
with a zero low byte. The implementation in [`exercise.c`](exercise.c) is "fast" because it
reads the buffer through a `uint16_t *`. It has three problems:

1. it reads a `uint8_t` buffer through a `uint16_t` lvalue (a strict-aliasing violation),
2. at odd buffer offsets that's a misaligned access (UBSan: `load of misaligned address`), and
3. it sums host-order words and drops an odd final byte, so the value is wrong on this
   little-endian host.

```c
/* Returns the checksum as a numeric value: store it big-endian into the header field. */
uint16_t inet_checksum(const uint8_t *data, size_t len);
```

RFC 1071's example: bytes `00 01 F2 03 F4 F5 F6 F7` sum to `0x2DDF0`, which folds to `0xDDF2`,
so the checksum is `0x220D`.

<details><summary>Hint 1</summary>

Build each word from two bytes: `(uint32_t)data[i] << 8 | data[i + 1]`. That handles alignment,
aliasing and byte order in one go.
</details>
<details><summary>Hint 2</summary>

Accumulate into a `uint32_t` (or `uint64_t` for long buffers) and fold the carries at the end:
`while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);`.
</details>
<details><summary>Hint 3</summary>

Odd length: the last byte is the *high* half of a final word: `sum += (uint32_t)data[len - 1] << 8`.
</details>

## Follow-ups
- Verifying a received header: summing it *including* its checksum field gives `0xFFFF`, so the
  checksum of the whole header is 0. Why?
- How do production stacks make this fast without UB? (`memcpy` loads of 4 or 8 bytes, deferred
  byte swap, adding with carry. Ones'-complement addition is byte-order independent up to a
  final swap.)
