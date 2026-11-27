# Types, Bits and Strings on a Microcontroller

## Integer types

| Java | C++ (portable) | Notes |
|------|----------------|-------|
| `byte` (signed) | `int8_t` | For raw bytes use `uint8_t` — Java has no unsigned byte, C++ does |
| `short` | `int16_t` | |
| `int` | `int32_t` | Plain `int` is 16-bit on AVR, 32-bit on ARM. Don't assume |
| `long` | `int64_t` | 64-bit maths is slow on 32-bit MCUs. Use only when needed |
| `char` (UTF-16) | `char` (1 byte) | C++ `char` may be signed or unsigned depending on platform |
| `Integer.MAX_VALUE` | `std::numeric_limits<int32_t>::max()` | |
| `Integer.parseInt` | `std::from_chars` | No exceptions, no locale, no heap |
| `Integer.toString` | `std::to_chars` / `snprintf` | |

### Three traps that Java never showed you

1. **Signed overflow is undefined behaviour.** `int32_t x = INT32_MAX; x + 1;` may do anything.
   Unsigned types wrap modulo 2^N, which is well defined.
2. **Integer promotion.** Any type smaller than `int` is promoted to `int` before arithmetic.
   `uint8_t a = 200, b = 100; a + b` is `300` (an `int`), not `44`.
3. **Mixing signed and unsigned.** `-1 < 1U` is **false**: `-1` converts to `0xFFFFFFFF`.
   This repo builds with `-Wsign-conversion` so the compiler catches these.

## Bit manipulation cheat sheet

```cpp
reg |=  (1U << n);          // set bit n
reg &= ~(1U << n);          // clear bit n
reg ^=  (1U << n);          // toggle bit n
(reg >> n) & 1U             // test bit n
mask = ((1U << width) - 1U) << offset;
reg = (reg & ~mask) | ((value << offset) & mask);   // write a multi-bit field
(x & (x - 1)) == 0          // power of two? (x != 0)
```

Always use **unsigned** literals (`1U`) for shifts: `1 << 31` on a 32-bit `int` overflows.

C++20 `<bit>` gives portable access to CPU instructions: `std::popcount`, `std::countl_zero`
(→ ARM `CLZ`), `std::rotl`, `std::bit_cast` (type-pun without UB), `std::has_single_bit`.

## Strings without a heap

| Need | Use |
|------|-----|
| Read-only view of text (args, parsing) | `std::string_view` |
| Build formatted text | `char buf[N]` + `snprintf` (bounded!) |
| Parse numbers | `std::from_chars` |
| Format numbers | `std::to_chars` |
| Fixed-capacity owned string | `etl::string<N>` or your own wrapper |

`std::string` allocates once the text exceeds the small-string buffer (~15 chars). Many
firmware projects ban it; check your project's rules.

## const / constexpr / consteval / volatile

- `const` — you promise not to modify. Value may be computed at runtime.
- `constexpr` variable — computed at compile time. On an MCU, `constexpr` arrays go to
  **flash** (`.rodata`), saving RAM.
- `constexpr` function — *can* run at compile time when given constant inputs.
- `consteval` function — *must* run at compile time. Great for baud-rate dividers, CRC tables.
- `volatile` — every read/write really happens, in program order. Use for memory-mapped
  registers and variables changed by an ISR. **Not** a replacement for atomics (see 09).

Example in `_4`: 115200 baud from a 16 MHz clock gives divider 9, but the real baud
rate is then 111 111 (3.5 % off). That's too far for reliable UART. The builder in
`12_design_patterns/builder` catches this at compile time.
