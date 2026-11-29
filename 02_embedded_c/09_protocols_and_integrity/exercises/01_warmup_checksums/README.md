# 01 · Warm-up · Three checksums: sum, XOR and Fletcher-16

**Type:** implement · **Time:** 15 min

Before CRCs, many protocols used cheaper checks, and plenty still do: NMEA sentences (XOR),
Intel HEX records (two's-complement sum), and Fletcher checksums in some binary protocols.

```c
/* Two's-complement 8-bit checksum: the byte that makes the sum of all data bytes plus the
 * checksum equal 0 modulo 256 (as in Intel HEX records). */
uint8_t checksum_sum8(const uint8_t *p, size_t n);

/* XOR of all bytes (as in NMEA 0183 sentences). */
uint8_t checksum_xor8(const uint8_t *p, size_t n);

/* Fletcher-16: two running sums modulo 255, a = sum of bytes, b = sum of the successive a values;
 * the result is (b << 8) | a. Fletcher-16 of "abcde" is 0xC8F0. */
uint16_t fletcher16(const uint8_t *p, size_t n);

/* Validate an NMEA sentence: "$<body>*<two uppercase or lowercase hex digits>", where the
 * checksum is the XOR of the bytes of <body> (between '$' and '*'). Anything after the two hex
 * digits (such as "\r\n") is ignored. */
bool nmea_valid(const char *sentence);
```

```sh
ctest --preset debug -L exercise -R checksums --output-on-failure
```

<details><summary>Hint 1</summary>

`checksum_sum8` is `(uint8_t)(0u - sum)`: the negation in unsigned arithmetic.
</details>
<details><summary>Hint 2</summary>

Fletcher-16 reduces both sums modulo 255 after every byte, so neither can overflow 16 bits.
</details>
<details><summary>Hint 3</summary>

For NMEA, find the `'$'` at the start and the `'*'`, XOR everything between them, then parse two
hex digits and compare. A missing `'*'` or a non-hex digit makes the sentence invalid.
</details>
