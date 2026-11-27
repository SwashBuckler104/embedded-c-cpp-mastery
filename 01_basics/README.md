# 01 — Basics for Embedded C++

The foundation, rebuilt for microcontrollers: exact-width integer types, bit manipulation,
heap-free strings, and the `const`/`constexpr`/`volatile` family.

> Java origin: `01_basics` (IntegerTest, LongTest, StringTest, StringBuilderTest, CharTest)

## Action Plan
- [x] Fixed-width types (`uint8_t`…`int64_t`), integer promotion, unsigned wrap vs signed-overflow UB (`src/_1_fixed_width_types.cpp`)
- [x] Bit manipulation: set/clear/toggle/test, read/write multi-bit fields, `<bit>` (`popcount`, `bit_cast`…) (`src/_2_bit_manipulation.cpp`)
- [x] Strings without the heap: char buffers, `snprintf`, `std::string_view`, `from_chars`/`to_chars`, zero-copy split (`src/_3_strings_without_heap.cpp`)
- [x] `const` vs `constexpr` vs `consteval` vs `volatile`; compile-time lookup tables in flash (`src/_4_const_constexpr_volatile.cpp`)
- [ ] Fixed-point arithmetic (Q15/Q16.16) for MCUs without an FPU
- [ ] Endianness: detecting it, `std::endian`, byte-swap helpers
- [ ] Control flow edge cases: `switch` fallthrough, `[[fallthrough]]`, `goto`-free cleanup
- [ ] Namespaces, `static` linkage, header/source split, include guards vs `#pragma once`

## Notes
- [`notes/_1_types_and_bits.md`](notes/_1_types_and_bits.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers (generated from `src/`)
- `src/` — reference solutions; each file is a self-checking program
