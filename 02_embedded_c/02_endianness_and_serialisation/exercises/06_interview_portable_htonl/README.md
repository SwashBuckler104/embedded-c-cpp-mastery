# 06 · Interview · Write `htonl`/`ntohl` with no `#ifdef`

**Type:** implement · **Time:** 15-20 min

"Implement `htonl`." The standard answer checks the host's endianness. The elegant answer
needs no check at all: build the network-order *bytes* from the value, then read those bytes
back as the host's native value. The same source is correct on both kinds of host.

```c
uint32_t my_htonl(uint32_t host);   /* host order -> network (big-endian) order */
uint32_t my_ntohl(uint32_t net);    /* network order -> host order */
uint16_t my_htons(uint16_t host);
uint16_t my_ntohs(uint16_t net);
```

## Constraints
- No `#if`, no `__BYTE_ORDER__`, no run-time endianness test, no `<arpa/inet.h>`.
- The test compares with the system `htonl`/`htons`.

<details><summary>Hint 1</summary>

`htonl(x)` returns the 32-bit value whose *in-memory bytes* are `x`'s bytes in big-endian
order.
</details>
<details><summary>Hint 2</summary>

Fill `uint8_t b[4] = { x >> 24, x >> 16, x >> 8, x }` (with casts), then
`memcpy(&result, b, 4)`.
</details>
<details><summary>Hint 3</summary>

`ntohl` is the same transformation (it's an involution). On a little-endian host the compiler
turns this into a single `bswap`/`rev`, and on a big-endian host into nothing.
</details>

## Follow-ups
- Why does network order exist at all? Which protocols in your stack are little-endian on the
  wire (CAN is per-signal; USB, Bluetooth LE and many sensor registers are LE)?
- Is `my_htonl` a no-op on a big-endian MCU? Prove it from the code.
