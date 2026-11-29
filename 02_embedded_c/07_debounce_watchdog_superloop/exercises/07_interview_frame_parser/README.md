# 07 · Interview · A byte-by-byte frame parser that resynchronises

**Type:** implement · **Time:** 30-40 min

"Bytes arrive one at a time from a UART. Write the parser for this framing." This is one of the
most common embedded interview questions, because it combines a state machine, a checksum,
untrusted input, and recovery from noise.

```
 frame:  0xAA | LEN (1..32) | PAYLOAD (LEN bytes) | SUM
         SUM = (LEN + sum of payload bytes) mod 256
```

```c
typedef enum { PARSE_NONE, PARSE_FRAME, PARSE_ERROR } parse_result_t;

void           parser_init(frame_parser_t *p);
parse_result_t parser_feed(frame_parser_t *p, uint8_t byte, uint32_t now_ms);
```

## Rules
- Hunt for `0xAA`, ignoring anything else between frames.
- A `LEN` of 0 or above 32 is a framing error. A wrong `SUM` is a checksum error. Both return
  `PARSE_ERROR`, increment `p->errors`, and go back to hunting (the offending byte is not
  reconsidered as a start byte).
- On the `SUM` byte of a valid frame, return `PARSE_FRAME`. The payload is in `p->payload[0..p->len)`
  until the next call.
- **Inter-byte timeout:** if a frame is in progress and more than 10 ms have passed since the
  previous byte, the partial frame is dropped (counted in `p->errors`), and the new byte is
  processed from the hunting state. So a fresh `0xAA` immediately starts a new frame.
- Bounded memory, no heap. Never write past `payload[31]`.

**Expected complexity:** O(1) per byte.

## Follow-ups
- What if `0xAA` appears inside a payload? (It's fine: the parser is not hunting then. A stronger
  design escapes it, as COBS and SLIP do; see the protocols topic.)
- How would you make this robust against a corrupted `LEN` that makes it swallow the next frame?
  (The timeout, plus a maximum length, plus a stronger CRC.)

<details><summary>Hint 1</summary>

States: `HUNT`, `LEN`, `PAYLOAD`, `SUM`. Keep `len`, `idx` and a running `sum`.
</details>
<details><summary>Hint 2</summary>

Check the timeout first, before the `switch`: if not hunting and `now - last > 10`, reset to `HUNT`
and count an error. Then update `last = now`.
</details>
<details><summary>Hint 3</summary>

Start the running sum with `LEN` itself, and add each payload byte with `uint8_t` wraparound.
</details>
