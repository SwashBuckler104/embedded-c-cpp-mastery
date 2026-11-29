# Protocols and integrity: checksums, CRCs, framing and CAN

## 1. Why it matters

Every byte that crosses a wire or sits in flash can be corrupted: by noise on a UART cable, a
motor's EMI on a CAN bus, a power cut during a flash write. Firmware has to notice (a checksum or
CRC), find where messages begin and end in a byte stream (framing), and agree with the other side
on every bit of the format. Most "the sensor talks garbage" bugs are an integrity parameter or a
byte order that disagrees with the other end.

## 2. Mental model

```
 sender                                                   receiver
 payload ──► append check (CRC) ──► frame (COBS/SLIP) ──►  wire  ──► find frame ──► check ──► payload
                                                           noise:      resync on     drop if
                                                           bit flips,  delimiter     check fails
                                                           lost bytes

 CRC = remainder of (message as a polynomial over GF(2)) / generator polynomial
   message bits  1 1 0 1 0 0 1 1 1 0 1 1 0 0 | 0 0 0     (append width zero bits)
   divide by     1 0 1 1                                 (XOR instead of subtract, no carries)
   remainder     1 0 0  = the CRC; message + CRC divides exactly

 CAN arbitration (0 dominant, wired-AND):
   node A sends  0 1 1 0 0 1 ...    reads 0 1 1 0 0 0  -> sent 1, read 0: A lost, stops
   node B sends  0 1 1 0 0 0 ...    reads 0 1 1 0 0 0  -> B carries on, unaware
```

## 3. Core concepts

### 3.1 Checksums
An 8-bit sum (Intel HEX) or XOR (NMEA) costs a few instructions, but neither notices reordered
bytes, and paired bit flips can cancel. Fletcher-16 adds a second sum of the running sum, which
makes it position-sensitive, but it works modulo 255, so 0x00 and 0xFF look the same, and leading
zeros are invisible (exercises 01 and 02). Use them where a format requires them, or where code
size matters more than coverage.

### 3.2 CRCs
A CRC is polynomial division with XOR. A well-chosen n-bit CRC detects every single-bit error,
every burst of n bits or fewer, and every odd number of bit errors if the polynomial has (x + 1)
as a factor. "CRC-16" names a family, not one algorithm: width, polynomial, initial value,
reflection and final XOR must all match, and the standard check value (the CRC of `"123456789"`)
proves an implementation ([examples/crc_variants.c](examples/crc_variants.c)). A 256-entry table
makes it one lookup per byte and works in streaming pieces (exercise 03). Many MCUs have a CRC
peripheral, often CRC-32 only, with configurable parameters on newer parts. A CRC is linear, so it
detects accidents, not attackers. Use a MAC or a signature for that.

### 3.3 Framing
A byte stream needs boundaries. **SLIP** ends each packet with 0xC0 and escapes 0xC0 and 0xDB in
the data, simple but up to 2x overhead ([examples/slip_framing.c](examples/slip_framing.c)).
**COBS** removes every 0x00 so zero can be the delimiter, with at most one byte of overhead per
254 (exercise 04). Length-prefixed formats (start byte, length, payload, CRC) need a length bound
and an inter-byte timeout to resynchronise (see the frame parser in
[07 Debouncing, watchdogs and the super-loop](../07_debounce_watchdog_superloop/lesson.md)).
Always check the CRC before acting on any field, and bound every length before using it.

### 3.4 Byte order on the wire
Protocols choose: Modbus sends data big-endian but its CRC low byte first; CAN signals come in
both Intel (little-endian) and Motorola (big-endian) bit layouts. Loopback tests against your own
code can't catch a byte-order mistake, because both ends share it. Test against captured frames
from a real device or a published example (exercise 06). The portable load/store helpers from
[02 Endianness and serialisation](../02_endianness_and_serialisation/lesson.md) apply directly.

### 3.5 CAN
CAN is a multi-master bus with differential signalling, built-in CRC-15, ACK, error counting and
automatic retransmission. Identifiers (11-bit standard, 29-bit extended) are priorities: lower
wins arbitration bit by bit, without destroying the winning frame (exercise 07). Each ID must
have exactly one transmitter. Classic CAN carries up to 8 data bytes (CAN FD up to 64), and a
signal database (DBC) describes how signals are packed into them, by start bit, length, byte
order, scale and offset (exercise 05). Hardware filters, `(id & mask) == (filter & mask)`, keep
irrelevant frames from interrupting the CPU. Nodes that see too many errors become error-passive,
then bus-off, which isolates a faulty node from the bus.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| CRC parameters copied from a different "CRC-16" | every frame rejected; check with `"123456789"` |
| CRC bytes appended in the wrong order | works in loopback, fails against real devices |
| acting on a length field before the CRC check | out-of-bounds read or write on a corrupted frame |
| no inter-byte timeout in a stream parser | one lost byte desynchronises it until reboot |
| `uint8_t` shifted left without a cast to `unsigned` | `-Wsign-conversion` errors; `<< 24` into the sign bit is UB |
| summing bytes for "integrity" of firmware images | swapped or zeroed regions pass unnoticed |
| Motorola signal decoded with Intel numbering | values scrambled across bytes |
| two nodes sending the same CAN ID | collisions in the data field, error frames, bus-off |
| filter mask too broad | interrupt load from frames nobody needs |
| a CRC used as an authenticity check | anyone can recompute it after tampering |

## 5. MISRA / CERT lens

- MISRA's essential-type rules make every promotion in shift-and-XOR code explicit, which is why
  CRC code in this topic casts to `unsigned` before shifting and back to the register width after.
- Defensive input handling (validate before use, bound every length) is expected by safety and
  security standards; communication safety layers add sequence counters, timeouts and CRCs on top
  of the bus's own checks, because the bus CRC doesn't catch a stale or misrouted message.
- **CERT C:** INT34-C (shift amounts within range), INT31-C (narrowing conversions don't lose
  data), ARR30-C (don't form out-of-bounds pointers from untrusted lengths).

## 6. Interview questions

1. **[CORE]** Why use a CRC instead of a checksum?
   <details><summary>Answer</summary>

   A sum or XOR misses reordered bytes and many multi-bit errors. A CRC with a good polynomial
   detects every single-bit error, every burst up to its width, and nearly all other errors
   (probability of a miss about 2^-n), for little more cost with a table or hardware unit.
   </details>
2. How do you make two CRC implementations agree?
   <details><summary>Answer</summary>

   Match all five parameters (width, polynomial, initial value, input and output reflection, final
   XOR), then confirm with the check value: the CRC of `"123456789"`. Also agree on which bytes are
   covered and the byte order of the transmitted CRC.
   </details>
3. How does a table-driven CRC work?
   <details><summary>Answer</summary>

   The table holds the CRC contribution of each possible top byte. For each input byte, index the
   table with (top byte of the register XOR the input byte), shift the register by 8 and XOR the
   entry: one lookup per byte instead of 8 shift/XOR steps, for 256 entries of table.
   </details>
4. **[CORE]** How do you frame packets on a UART?
   <details><summary>Answer</summary>

   Either a delimiter with stuffing (SLIP, or COBS with a 0x00 delimiter and bounded overhead), or a
   header with a start byte, a bounded length and a CRC, plus an inter-byte timeout. In every case
   the receiver must be able to resynchronise after losing bytes, and must verify the CRC before
   using the contents.
   </details>
5. **[CORE]** How does CAN arbitration work?
   <details><summary>Answer</summary>

   Dominant 0 overrides recessive 1. Every node transmitting reads back each arbitration bit; a node
   that sent recessive and reads dominant stops and becomes a receiver. The lowest identifier wins
   without the frame being damaged, so IDs are priorities. A standard frame beats an extended frame
   with the same leading 11 bits, and a data frame beats a remote frame with the same ID.
   </details>
6. What happens when a CAN node keeps failing?
   <details><summary>Answer</summary>

   Transmit and receive error counters rise on errors and fall on successes. Above 127 the node is
   error-passive (it can only send recessive error flags); above 255 on transmit it goes bus-off
   and stops participating until it has seen enough recessive bits and software or hardware
   restarts it.
   </details>
7. What's the difference between Intel and Motorola signal layout in a CAN frame?
   <details><summary>Answer</summary>

   Intel is little-endian: the start bit is the LSB and the signal continues to higher bit numbers.
   Motorola is big-endian: the start bit is the MSB, bits continue downward within a byte and then
   into bit 7 of the next byte. Mixing them up scrambles any signal that crosses a byte boundary.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Three checksums: sum, XOR and Fletcher-16](exercises/01_warmup_checksums/README.md) |
| 02 | warm-up | predict the output | [Which check catches which error?](exercises/02_warmup_predict_detection/README.md) |
| 03 | core | implement | [A table-driven, streaming CRC-16](exercises/03_core_crc16_table/README.md) |
| 04 | core | implement | [COBS: framing with a fixed, tiny overhead](exercises/04_core_cobs/README.md) |
| 05 | core | implement | [Pack and unpack CAN signals (Intel and Motorola bit order)](exercises/05_core_can_signals/README.md) |
| 06 | core | find the bug | [The Modbus master that only talks to itself](exercises/06_core_find_bug_modbus_crc/README.md) |
| 07 | interview | implement | [CAN arbitration and acceptance filters](exercises/07_interview_can_arbitration/README.md) |
| 08 | interview | quiz | [Integrity checks, framing and CAN](exercises/08_interview_integrity_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _02_protocols --output-on-failure
```

## 8. Further reading

- Ross N. Williams, *A Painless Guide to CRC Error Detection Algorithms* (free online): the
  parameter model (width, poly, init, reflection, xorout) and table-driven implementations.
- Philip Koopman, *Best CRC Polynomials* (free online, Carnegie Mellon University): which
  polynomials detect what, by data length and Hamming distance.
- Stuart Cheshire and Mary Baker, "Consistent Overhead Byte Stuffing", *IEEE/ACM Transactions on
  Networking*, 1999: the COBS algorithm and its overhead bounds.
- J. Romkey, *RFC 1055: A Nonstandard for Transmission of IP Datagrams over Serial Lines: SLIP*
  (free).
- Texas Instruments, application report *SLOA101: Introduction to the Controller Area Network
  (CAN)* (free): arbitration, frame formats and error handling.
- Modbus Organization, *MODBUS over Serial Line Specification and Implementation Guide* (free):
  RTU framing and the CRC.
