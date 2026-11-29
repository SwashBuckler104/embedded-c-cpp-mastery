# 02 · Warm-up · Predict the output: which check catches which error?

**Type:** predict the output · **Time:** 10-15 min

A 4-byte message `10 00 30 40` is protected four ways: the 8-bit two's-complement sum, the 8-bit
XOR, Fletcher-16 (both from [exercise 01](../01_warmup_checksums/README.md)), and
CRC-16/CCITT-FALSE ([examples/crc_variants.c](../../examples/crc_variants.c)). Five corrupted
versions arrive. For each, the program prints `1` if a check's value differs from the original
(the error is detected) and `0` if not, in the order sum8, xor8, Fletcher-16, CRC-16.

```c
const uint8_t sent[] = {0x10, 0x00, 0x30, 0x40};
const uint8_t errors[5][5] = {
    {0x30, 0x00, 0x10, 0x40},        /* 1: bytes 0 and 2 swapped */
    {0x18, 0x00, 0x30, 0x40},        /* 2: one bit flipped (bit 3 of byte 0) */
    {0x90, 0x00, 0xB0, 0x40},        /* 3: bit 7 flipped in bytes 0 and 2 */
    {0x00, 0x10, 0x00, 0x30, 0x40},  /* 4: a 0x00 byte inserted at the start (5 bytes) */
    {0x10, 0xFF, 0x30, 0x40},        /* 5: byte 1 changed from 0x00 to 0xFF */
};
for each error: printf("%d %d %d %d\n", sum8 differs, xor8 differs, fletcher differs, crc differs);
```

Write the five lines in [`answer.txt`](answer.txt), like `1 0 1 1`.

```sh
ctest --preset debug -L exercise -R predict_detection --output-on-failure
```

<details><summary>Hint 1</summary>

Sum and XOR don't depend on byte order. Flipping the same bit in two bytes cancels in XOR, and
flipping bit 7 twice adds 256 to the sum, which is 0 modulo 256.
</details>
<details><summary>Hint 2</summary>

Fletcher works modulo 255: a byte of 0x00 and a byte of 0xFF are the same value to it. A leading
zero byte adds 0 to both of its sums.
</details>
<details><summary>Hint 3</summary>

A CRC with a non-zero initial value sees leading zeros, and catches every error that short.
</details>
