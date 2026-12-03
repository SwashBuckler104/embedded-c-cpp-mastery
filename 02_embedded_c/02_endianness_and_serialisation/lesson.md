# Endianness and portable serialisation

## 1. Why it matters

Robots are networks of processors that disagree about byte order: a little-endian Cortex-M
talks CAN to a motor controller, UART to a companion computer, Ethernet (big-endian network
order) to a ground station, and SPI to sensors whose registers may be either. Every value that
crosses a wire or a file needs an explicit byte order. Code that "just copies the struct"
works until the first time the two ends differ in endianness, padding or alignment.

## 2. Mental model

Memory is a sequence of bytes. A 32-bit value occupies four consecutive addresses, and
**endianness is the rule for which byte goes where**:

```
value 0x11223344          address:  +0    +1    +2    +3
  little-endian (x86, Cortex-M,     0x44  0x33  0x22  0x11   LSB at the lowest address
  RISC-V, AArch64 default)
  big-endian (network order,        0x11  0x22  0x33  0x44   MSB at the lowest address
  some DSPs, PowerPC)
```

Arithmetic, shifts and masks act on **values**, not on memory, so `(v >> 24) & 0xFF` is the
most significant byte on every machine. Endianness only appears when you look at the *bytes in
memory*: through a `uint8_t *`, `memcpy`, a union, DMA, or a wire.

That gives the rule for portable code: **convert between values and byte sequences with shifts,
one byte at a time.** The same source is then correct on any host, at any alignment, with any
struct padding.

```
 struct in RAM (12 bytes, padded)       wire format (7 bytes, specified)
 +----+----+----+----+                  +----+----+----+----+----+----+----+
 | id      | pad pad |                  | id LE   | temp_milli_c LE   |flgs|
 | temp_milli_c      |   --serialise->  +----+----+----+----+----+----+----+
 |flgs| pad pad pad  |   field by field   no padding, explicit byte order
 +----+----+----+----+
```

## 3. Core concepts

### 3.1 Detecting byte order
From [examples/detect_and_swap.c](examples/detect_and_swap.c): store `0x01020304` and look at
the first byte through a character pointer or `memcpy`. At compile time GCC and Clang define
`__BYTE_ORDER__`. You rarely need either, because shift-based code doesn't care.

### 3.2 Byte swapping
Mask-and-shift `bswap32` compiles to one `BSWAP` (x86) or `REV` (ARM) at `-O2`.
`__builtin_bswap16/32/64` are the explicit versions. Cortex-M also has `REV16` (swap the bytes
in each halfword) and `REVSH` (swap and sign-extend a halfword).

### 3.3 Load/store helpers: the only serialisation API you need
From [examples/portable_serialise.c](examples/portable_serialise.c):

```c
static uint32_t get_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void put_be16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
```

The casts to `uint32_t` before shifting matter: `p[3] << 24` would otherwise be computed in
`int` and overflow (UB) for bytes ≥ 0x80.

### 3.4 Signed and floating-point fields
- Signed to bytes: convert to the unsigned type of the same width (well defined, modular),
  then serialise.
- Bytes to signed: converting an out-of-range unsigned value to a signed type is
  implementation-defined. Use `memcpy` into the signed type to reinterpret the bits, or
  arithmetic (`(int32_t)u - 65536` for 16-bit values above 32767).
- `float`/`double`: `memcpy` to `uint32_t`/`uint64_t`, then serialise the integer. This
  assumes both ends use IEEE-754, which every relevant MCU and PC does. Document it in the
  protocol spec.

### 3.5 Network order and `htonl`
Network protocols (IP, TCP, UDP) are big-endian. `htonl` means host-to-network-long. Portable
implementations need no `#ifdef`: build the big-endian *bytes* with shifts and `memcpy` them
into a `uint32_t` (exercise 06). On a big-endian host that compiles to nothing.

### 3.6 Field order inside bits: CAN signals
CAN DBC files mix Intel (little-endian) and Motorola (big-endian) signals in one frame, with
bit numbering that differs between tools. Decoding them is a favourite automotive and
robotics interview question (exercise 08).

## 4. Pitfalls and UB

| Mistake | Consequence | Detected by |
|---|---|---|
| `*(uint32_t *)(buf + off)` | misaligned access (HardFault on M0, UB everywhere), aliasing violation, host-order result | UBSan `alignment` |
| `memcpy(&hdr, buf, sizeof hdr)` | fixes alignment and aliasing, but **not** byte order or padding | tests on a BE host or against a spec vector |
| `p[3] << 24` with `uint8_t p[]` | `int` overflow for bytes ≥ 0x80 | UBSan `shift` |
| `fwrite(&s, sizeof s, 1, f)` | padding bytes (with stale data) go on the wire; layout depends on ABI | review |
| `(int16_t)u` for `u > 32767` | implementation-defined | MISRA checkers |
| Packed structs over a wire buffer | unaligned member access; on GCC taking `&packed.member` warns (`-Waddress-of-packed-member`) | compiler |

## 5. MISRA / CERT lens

- **MISRA C:2012, pointer conversions (Rules 11.x).** Converting a pointer to a different
  object type is restricted, because it can create misaligned pointers and aliasing
  violations. Casting a byte buffer to a struct pointer is exactly what these rules target.
  Character-type access is the permitted way to inspect object representations.
- MISRA C's union rule (advisory) discourages unions for type punning, because the result
  depends on representation. A deviation is commonly recorded for well-understood cases.
- **CERT C, EXP rules.** Don't access an object through a pointer to an incompatible type, and
  don't convert pointers to more strictly aligned types.
- **CERT C, POS/FIO practice.** Serialise explicitly: don't write structs with padding to files
  or sockets.

## 6. Interview questions

1. **[CORE]** What is endianness? How do you detect it at run time?
   <details><summary>Answer</summary>

   The order in which the bytes of a multi-byte value are stored in memory. Little-endian puts
   the least significant byte at the lowest address. Detect it by storing `0x01020304` and
   checking whether the first byte (via `unsigned char *` or `memcpy`) is `0x04`.
   </details>
2. **[CORE]** Write `bswap32` without builtins.
   <details><summary>Answer</summary>

   `((x & 0xFF) << 24) | ((x & 0xFF00) << 8) | ((x >> 8) & 0xFF00) | (x >> 24)` on a `uint32_t`.
   Compilers turn it into one instruction.
   </details>
3. **[CORE]** How do you read a big-endian 32-bit field at an arbitrary offset in a receive
   buffer, portably?
   <details><summary>Answer</summary>

   `((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]`. No casts of
   `p` to wider pointer types (misalignment, aliasing), and no host-endianness dependence.
   </details>
4. **[CORE]** Why not send a struct with `memcpy` or `write(fd, &s, sizeof s)`?
   <details><summary>Answer</summary>

   Padding (size and contents depend on the ABI, and may leak stale data), host byte order,
   type sizes that vary between compilers, and an alignment requirement on the receive side.
   Serialise field by field to a documented format.
   </details>
5. Implement `htonl` without any `#ifdef`.
   <details><summary>Answer</summary>

   Build `uint8_t b[4] = {x >> 24, x >> 16, x >> 8, x}` (with casts), then
   `memcpy(&r, b, 4); return r;`. Correct on both kinds of host.
   </details>
6. How do you serialise a `float`?
   <details><summary>Answer</summary>

   `memcpy` it into a `uint32_t` (never a pointer cast), then write that integer in the
   protocol's byte order. Document that the format is IEEE-754 binary32.
   </details>
7. Which is faster on Cortex-M4, byte-wise assembly or `memcpy` plus `REV`?
   <details><summary>Answer</summary>

   With optimisation, GCC usually recognises byte-wise assembly and emits an unaligned `LDR`
   (M3/M4 support unaligned single loads) plus `REV`. On Cortex-M0 it must stay byte loads,
   since unaligned word loads fault there. Measure: the source can stay portable either way.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Detect the host's byte order](exercises/01_warmup_detect_endianness/exercise.c) |
| 02 | warm-up | implement | [Byte swaps](exercises/02_warmup_byte_swap/exercise.c) |
| 03 | core | implement | [Endian-explicit load/store helpers](exercises/03_core_load_store_helpers/exercise.c) |
| 04 | core | implement | [Serialise an IMU packet](exercises/04_core_serialise_imu_packet/exercise.c) |
| 05 | core | find the bug | [Casting a byte buffer to a header struct](exercises/05_core_find_bug_header_cast/exercise.c) |
| 06 | interview | implement | [htonl/ntohl with no #ifdef](exercises/06_interview_portable_htonl/exercise.c) |
| 07 | interview | predict | [One word, three views](exercises/07_interview_predict_union_bytes/exercise.c) |
| 08 | interview | implement | [CAN signals in Intel and Motorola order](exercises/08_interview_can_signal_decode/exercise.c) |

## 8. Further reading

- Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Section 2.1.3
  "Addressing and Byte Ordering".
- Rob Pike, "The byte order fallacy" (blog post, 2012): the case for shift-based decoding.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the material on object
  representations and the C23 `<stdbit.h>` endian utilities.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the chapters on
  communicating with peripherals.
