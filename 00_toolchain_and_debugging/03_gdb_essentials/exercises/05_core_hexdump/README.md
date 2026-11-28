# 05 · Core · A hexdump line formatter

**Type:** implement · **Time:** 20-30 min

When there's no debugger (a field unit, a production line, a bootloader), firmware dumps memory
over a UART in the familiar `xxd` / GDB `x/16xb` layout. Write the formatter for one line:

```c
/* Format up to 16 bytes from data, labelled with address addr, into out:
 *   "20001000: 48 65 6c 6c 6f 00 ff 7e 0a 01 02 03 04 05 06 07  |Hello..~........|"
 * Returns the string length (excluding '\0'), or 0 if out is too small or n > 16. */
size_t hexdump_line(const uint8_t *data, size_t n, uint32_t addr, char *out, size_t cap);
```

## Format, exactly
- 8 lower-case hex digits of the address, then `": "`.
- For each of the 16 byte positions: two lower-case hex digits and a space. Positions past `n`
  are three spaces, so the ASCII column always starts at the same place.
- One more space, then `|`, then one character per byte present (`0x20`..`0x7e` as itself,
  anything else as `.`), then `|`.
- A full line is therefore `8 + 2 + 16*3 + 1 + 1 + 16 + 1 = 77` characters. A line with `n` bytes
  has `61 + n` characters.

## Constraints
- No `printf`-family functions (a bootloader often doesn't link them): write the hex digits
  yourself.
- Never write past `out[cap - 1]`. Check the size first.

**Expected complexity:** O(16).

<details><summary>Hint 1</summary>

`static const char hex[] = "0123456789abcdef";`, then `hex[b >> 4]` and `hex[b & 0xF]`.
</details>
<details><summary>Hint 2</summary>

Compute the length up front (`61 + n`) and return 0 if `cap < len + 1`. After that, you can write
without further checks.
</details>
<details><summary>Hint 3</summary>

Address digits: shift right by 28, 24, ..., 0 and mask with `0xF`.
</details>
