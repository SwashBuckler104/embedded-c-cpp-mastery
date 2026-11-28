# 07 · Interview · Predict the output: one word, three views

**Type:** predict the output · **Time:** 10 min

Assume a **little-endian** host. Reading a union member other than the one last written is
defined in C (the bytes are reinterpreted), though not in C++. Write each printed line in
[`answer.txt`](answer.txt).

```c
union {
    uint32_t word;
    uint16_t halves[2];
    uint8_t bytes[4];
} u;
u.word = 0x12345678u;
printf("0x%02X\n", u.bytes[0]);                          /* 1 */
printf("0x%02X\n", u.bytes[3]);                          /* 2 */
printf("0x%04X\n", u.halves[0]);                         /* 3 */
printf("0x%04X\n", u.halves[1]);                         /* 4 */
u.bytes[0] = 0xFF;
printf("0x%08X\n", (unsigned)u.word);                    /* 5 */
uint16_t h = 0x0102;
printf("%u\n", (unsigned)*(const uint8_t *)&h);          /* 6 */
printf("0x%08X\n", (unsigned)__builtin_bswap32(u.word)); /* 7 */
```

<details><summary>Hint 1</summary>

Write out the four bytes of `0x12345678` in address order for a little-endian machine first.
</details>
<details><summary>Hint 2</summary>

`halves[0]` is made of bytes 0 and 1, read as a little-endian 16-bit value.
</details>
<details><summary>Hint 3</summary>

After line 5 the word's lowest-addressed byte, its least significant one, is `0xFF`.
</details>

## Follow-ups
- Which lines change on a big-endian host, and to what?
- Why is the same union trick undefined behaviour in C++, and what replaces it? (`memcpy` or
  `std::bit_cast`.)
