# 08 · Interview · Quiz: integrity checks, framing and CAN

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | A CRC-16 detects every single-bit error in a message. |
| 2 | A CRC-16 detects every burst error of 16 bits or fewer. |
| 3 | An 8-bit sum checksum detects two bytes being swapped. |
| 4 | Two CRC-16 implementations with the same polynomial always produce the same value. |
| 5 | A CRC protects against deliberate tampering as well as against noise. |
| 6 | COBS-encoded data never contains a 0x00 byte. |
| 7 | SLIP's worst-case overhead is one extra byte per 254 bytes of payload. |
| 8 | On a CAN bus, the frame with the numerically lowest identifier wins arbitration. |
| 9 | Two CAN nodes may safely transmit data frames with the same identifier. |
| 10 | Classic CAN carries at most 8 data bytes per frame, CAN FD up to 64. |
| 11 | A CAN node that accumulates too many transmit errors eventually goes bus-off and stops transmitting. |
| 12 | Modbus RTU sends register values big-endian but its CRC low byte first. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

A CRC is defined by its width, polynomial, initial value, reflection and final XOR, not the
polynomial alone. It's a linear function, so anyone who can change the data can fix up the CRC.
Authentication needs a MAC or a signature.
</details>
<details><summary>Hint 2</summary>

SLIP escapes each special byte into two, so a payload made of them doubles. COBS is the one with
a fixed bound.
</details>
