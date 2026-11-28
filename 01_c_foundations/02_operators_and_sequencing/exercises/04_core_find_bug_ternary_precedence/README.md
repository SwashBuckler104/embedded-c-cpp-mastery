# 04 · Core · Find the bug: the frame that is always two bytes long

**Type:** find the bug · **Time:** 10-15 min

A radio link sends frames of `[4-byte header][payload][optional 2-byte CRC]`. Bit 7 of the
header's flags byte says whether the CRC is present. The transmit path sizes its DMA transfer
with `frame_length()`:

```c
#define FRAME_HEADER  4u
#define FLAG_HAS_CRC  0x80u
size_t frame_length(size_t payload_len, uint8_t flags);
```

Every frame on the air is 0 or 2 bytes long. The code in [`exercise.c`](exercise.c) compiles
with no warnings on GCC or Clang under `-Wall -Wextra`. Find the bug and fix it.

<details><summary>Hint 1</summary>

Where does the condition of the `?:` start?
</details>
<details><summary>Hint 2</summary>

`?:` has lower precedence than `+`, so the whole sum
`FRAME_HEADER + payload_len + (flags & FLAG_HAS_CRC)` is the condition, and the result is
`2u` or `0u`.
</details>
<details><summary>Hint 3</summary>

Parenthesise the conditional, or better, compute the CRC length in its own named variable. Clang
warns about this pattern when the condition is a `bool`, but not when it's a mask expression.
</details>
