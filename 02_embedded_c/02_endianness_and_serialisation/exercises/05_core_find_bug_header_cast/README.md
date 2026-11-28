# 05 · Core · Find the bug: casting a byte buffer to a header struct

**Type:** find the bug · **Time:** 15-20 min

A parser receives frames whose header is big-endian `{ uint16_t type; uint16_t length;
uint32_t seq; }`, followed by the payload. The code in [`exercise.c`](exercise.c) casts the
receive buffer to a struct pointer. It worked in a demo where the frame started at offset 0
of an aligned buffer, on a big-endian DSP. On the new little-endian Cortex-M target, with
frames starting at arbitrary offsets in a ring buffer, it fails in three ways:

1. wrong values (byte order),
2. UBSan: `member access within misaligned address ... which requires 4 byte alignment` (and a HardFault on
   Cortex-M0, where unaligned loads trap),
3. it reads through an `frame_hdr_t *` that points into a `uint8_t` array, which violates
   strict aliasing.

```c
typedef struct { uint16_t type; uint16_t length; uint32_t seq; } frame_hdr_t;
#define FRAME_HDR_SIZE 8u
/* Parse the 8-byte big-endian header at `p` (any alignment). false if avail < 8. */
bool parse_header(const uint8_t *p, size_t avail, frame_hdr_t *out);
```

Fix it without changing the signature.

<details><summary>Hint 1</summary>

The struct can describe the *decoded* header. It must never be laid over the *raw* bytes.
</details>
<details><summary>Hint 2</summary>

Decode each field from bytes: `type = (uint16_t)((p[0] << 8) | p[1])`, and so on.
</details>
<details><summary>Hint 3</summary>

`memcpy(&hdr, p, 8)` fixes alignment and aliasing but not byte order, and it silently
depends on the struct having no padding. Byte-wise decoding fixes all three.
</details>
