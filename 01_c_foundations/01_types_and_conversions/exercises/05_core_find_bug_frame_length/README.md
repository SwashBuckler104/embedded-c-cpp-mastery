# 05 · Core · Find the bug: the frame-length check that lets everything through

**Type:** find the bug · **Time:** 15-20 min

A serial protocol sends frames of `[4-byte header][payload]`, and the receiver gets the total
frame length as a `uint16_t` from the DMA controller. `payload_length()` must reject frames
that are shorter than the header or whose payload is longer than `MAX_PAYLOAD`, and
otherwise report the payload length.

```c
#define FRAME_HEADER 4u
#define MAX_PAYLOAD  256u
bool payload_length(uint16_t frame_len, size_t *out);
```

[`exercise.c`](exercise.c) compiles without a single warning under
`-Wall -Wextra -Wconversion -Wsign-conversion` and handles every normal frame correctly. A
fuzzer then finds that a 2-byte frame is accepted with a payload length of
18446744073709551614 bytes, which the caller passes to `memcpy`. Find out why, and fix it.

Run the tests: `ctest --preset asan-ubsan -L exercise -R frame_length --output-on-failure`

<details><summary>Hint 1</summary>

What is the type of `frame_len - FRAME_HEADER`? Then what is the type of
`frame_len - HEADER_BYTES` when `HEADER_BYTES` is a plain `int`?
</details>
<details><summary>Hint 2</summary>

`uint16_t` promotes to `int`, so `2 - 4` is `-2`, a perfectly valid `int`. `-2 > 256` is false,
so the length check passes. The explicit cast to `size_t` then turns `-2` into a huge number.
</details>
<details><summary>Hint 3</summary>

Check the lower bound separately and first (`frame_len < FRAME_HEADER`), *then* subtract.
Doing the arithmetic in an unsigned type would also "work" here, but the lower-bound check
states the intent.
</details>
