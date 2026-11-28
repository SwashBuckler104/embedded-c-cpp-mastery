# 06 · Interview · Build a lookup table once, on first use

**Type:** implement · **Time:** 20-30 min

Table-driven CRC-8 (polynomial 0x07, initial value 0x00, no reflection, the variant SMBus PEC
uses) needs a 256-byte table. Build it **lazily**: the first call to `crc8_table()` computes
it, and every later call returns the same pointer without recomputing.

```c
const uint8_t *crc8_table(void);          /* same pointer every call; built once */
uint32_t crc8_table_builds(void);         /* how many times the table was computed */
uint8_t crc8(const uint8_t *data, size_t len);   /* uses the table */
```

Check value: `crc8("123456789", 9) == 0xF4`.

## Constraints
- Table and "built" flag are `static` (no heap, no exported globals).
- The table entry for byte `i`: start with `crc = i`, then 8 times: if the top bit is set,
  `crc = (crc << 1) ^ 0x07`, else `crc <<= 1` (keeping 8 bits).

<details><summary>Hint 1</summary>

Two statics inside `crc8_table`: the array and a `bool built`. Or put them at file scope so
`crc8_table_builds` can see the counter.
</details>
<details><summary>Hint 2</summary>

Table-driven step: `crc = table[crc ^ byte]`.
</details>
<details><summary>Hint 3</summary>

Cast after every shift: `(uint8_t)(crc << 1)`. Otherwise integer promotion keeps the 9th bit
and `-Wconversion` complains. Use `if`/`else` rather than `?:` with two `uint8_t` arms: the
conditional operator promotes both arms to `int`, so the assignment is narrowing again.
</details>

## Follow-ups (the real interview)
- Is this thread-safe? What happens if two RTOS tasks call it at the same time on first use?
  (In C you'd use `call_once`, a mutex, or build it in init code before the scheduler starts.
  In C++, a function-local `static` has thread-safe initialisation, unless the toolchain uses
  `-fno-threadsafe-statics`, which is common on MCUs.)
- Why might you prefer a `const` table generated at build time? (It sits in flash, costs no
  RAM and no start-up time, and can't be corrupted. In C++ a `constexpr` function can generate
  it.)
- Trade-offs between table-driven, nibble-table (16 entries) and bitwise CRC on a small MCU.
