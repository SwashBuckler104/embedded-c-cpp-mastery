# 04 · Core · COBS: framing with a fixed, tiny overhead

**Type:** implement · **Time:** 30-40 min

Consistent Overhead Byte Stuffing removes every `0x00` from a packet, so `0x00` can mark the end
of each frame on the wire. A receiver that loses sync just discards bytes until the next zero. The
overhead is one byte, plus one more per 254 bytes of payload, however unlucky the data.

The encoding splits the data at each zero. Each piece becomes a **code byte** (the piece's
length + 1) followed by the piece's non-zero bytes; the zero itself is implied. A code of `0xFF`
means 254 data bytes with **no** implied zero after them. The final piece has no implied zero
either.

```
data:     11 22 00 33          ->  03 11 22 02 33
data:     11 00 00 00          ->  02 11 01 01 01
data:     00                   ->  01 01
data:     (empty)              ->  01
data:     01 02 ... FE (254)   ->  FF 01 02 ... FE
data:     01 02 ... FF (255)   ->  FF 01 02 ... FE 02 FF
```

The functions below work on one frame without its `0x00` delimiter.

```c
/* Worst-case encoded size for n data bytes: n + n / 254 + 1. */
size_t cobs_max_encoded(size_t n);

/* Encode n bytes. Returns the encoded length, or 0 if it wouldn't fit in cap. */
size_t cobs_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);

/* Decode a frame. Returns false on malformed input (empty, contains 0x00, a code byte that
 * points past the end) or if the result wouldn't fit in cap. */
bool cobs_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_len);
```

**Expected complexity:** O(n), single pass, no extra buffer. When encoding, reserve the code byte's
position and fill it in once the piece's length is known.

```sh
ctest --preset debug -L exercise -R _04_core_cobs --output-on-failure
```

<details><summary>Hint 1</summary>

Encoding: keep `code_pos` (where the current code byte goes) and `code` (starting at 1). A
non-zero byte is copied and increments `code`. A zero writes `code` at `code_pos` and starts a new
piece. When `code` reaches 0xFF and more input remains, close the piece the same way.
</details>
<details><summary>Hint 2</summary>

Decoding: read a code, copy `code - 1` bytes (each must exist and be non-zero), and then output a
zero only if `code != 0xFF` and there is more input.
</details>
