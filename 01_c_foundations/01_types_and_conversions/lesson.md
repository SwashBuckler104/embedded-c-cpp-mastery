# Types, integer sizes, promotion and conversions

## 1. Why it matters

Firmware moves data between 8-bit registers, 16-bit ADC samples, 32-bit timers and 64-bit
timestamps, so almost every expression mixes widths and signedness. C converts silently
between them by fixed rules. Lengths that go negative, timeouts that fail after 49.7 days,
"unsigned" multiplications that overflow signed `int`, and `-1 > 0u` all come from not
knowing those rules.

## 2. Mental model

An integer object is N bits. Its *type* says how to read them (signed or unsigned) and how
wide the arithmetic is. The CPU does arithmetic in full registers, and C mirrors that: **no
arithmetic happens in a type narrower than `int`**.

```
 uint8_t a = 200, b = 100;      a + b

 step 1: integer promotion        step 2: usual arithmetic conversions
 a: 1100 1000  ->  int 200        both are int now: nothing to do
 b: 0110 0100  ->  int 100        result: int 300 (0x0000012C), no wrap

 uint8_t s = a + b;   step 3: conversion on assignment: 300 mod 256 = 44 (0x2C)
```

The decision tree for a binary operator on integers (`+ - * / % < == & | ^ ?:`):

```
 promote each operand: anything of rank below int (char, short, bit-fields, _Bool)
 becomes int if int can hold all its values, else unsigned int
        |
 same type?  -> done
        |
 same signedness?  -> convert to the wider one
        |
 unsigned operand's rank >= signed operand's rank?  -> signed converts to UNSIGNED  (-1 -> UINT_MAX)
        |
 signed type can represent every value of the unsigned one?  -> unsigned converts to SIGNED
        |
 otherwise: both convert to the unsigned version of the signed type
```

Typical sizes:

| Type | LP64 Linux (x86-64, AArch64) | ILP32 Cortex-M (arm-none-eabi) | Standard guarantees |
|---|---|---|---|
| `char` | 8 bits, **signed** on x86 | 8 bits, **unsigned** (AAPCS) | at least 8, signedness unspecified |
| `short` | 16 | 16 | at least 16 |
| `int` | 32 | 32 | at least 16 |
| `long` | 64 | **32** | at least 32 |
| `long long` | 64 | 64 | at least 64 |
| pointer, `size_t` | 64 | 32 | - |

## 3. Core concepts

### 3.1 Use `<stdint.h>` for anything with a fixed width
`uint8_t`, `int16_t`, `uint32_t` and friends are exactly N bits, with no padding, and the
signed ones are two's complement. Use them for registers, wire formats and stored data.
`size_t` is for object sizes and indices, and `uintptr_t` is for addresses as integers.
`uint_fastN_t` means "at least N bits, whatever is fastest". It's useful for local counters,
but its size differs between targets. Plain `char` has implementation-defined signedness:
use it only for text. From [examples/integer_sizes.c](examples/integer_sizes.c):

```c
_Static_assert(sizeof(int) == 4, "this code assumes a 32-bit int");
char c = (char)0xFF;   /* reads back as -1 on x86, 255 on ARM */
```

### 3.2 Integer promotion
Every operand narrower than `int` becomes `int` first, including unsigned ones. Two
consequences surprise everyone ([examples/promotion_and_conversions.c](examples/promotion_and_conversions.c)):

```c
uint8_t mask = 0x0F;
~mask                 /* int -16 (0xFFFFFFF0), not 0xF0 */
(uint8_t)~mask        /* 0xF0: cast back to get 8 bits */

uint16_t x = 65535, y = 65535;
x * y                 /* int * int = 4294836225: signed overflow, UB */
(uint32_t)x * y       /* unsigned int arithmetic: fine */
```

The second one is in [examples/demo_ub_u16_multiply.c](examples/demo_ub_u16_multiply.c), and
UBSan reports it as `signed integer overflow: 65535 * 65535 cannot be represented in type 'int'`,
even though the code has no signed variables at all.

### 3.3 Signed meets unsigned
When the ranks are equal, the signed operand converts to unsigned. That's why `-1 < 0u` is
false, and why `strlen(a) - strlen(b) > 0` is true whenever the lengths differ. When the signed
type is wider and can hold all the unsigned values (LP64 `long` vs `unsigned int`), the
unsigned operand converts instead, so the same expression can behave differently on a 32-bit
MCU, where `long` and `int` are both 32 bits.

```c
int  i = -1;   i < 1u   /* false: i becomes 4294967295u */
long l = -1;   l < 1u   /* true on LP64 (long is wider); false on ILP32 */
```

`-Wsign-compare` (in `-Wall` for C++, `-Wextra` for C) and `-Wsign-conversion` catch most of
these at compile time, which is why this course builds with both and `-Werror`.

### 3.4 Conversions that lose information
- To an **unsigned** type: always defined, value modulo 2^N. `(uint8_t)300 == 44`,
  `(uint16_t)-1 == 65535`.
- To a **signed** type that can't hold the value: implementation-defined (GCC and Clang
  wrap). C23 still leaves this implementation-defined, even though it requires two's
  complement representation.
- **Floating to integer** when the truncated value doesn't fit: undefined behaviour. NaN is
  out of range too. Range-check in floating point first (exercise 07). UBSan reports it as
  `float-cast-overflow`, which this course enables explicitly because GCC's
  `-fsanitize=undefined` leaves it out.

### 3.5 Overflow: signed is UB, unsigned wraps
Unsigned arithmetic is modulo 2^N by definition. That makes it right for wrapping counters
(exercise 06: elapsed time is `now - start`, even across the wrap), and wrong for sizes,
because a wrapped size looks valid (exercise 04). Signed overflow is undefined, and the
optimiser assumes it never happens. See [10 Undefined behaviour](../10_undefined_behaviour/lesson.md).
Check *before* the operation (exercises 03, 04, 08).

### 3.6 Integer constants have types
`1` is `int`, `1u` is `unsigned int`, and `'a'` is `int` in C (but `char` in C++). A decimal
constant takes the first of `int`, `long`, `long long` that fits. A hex or octal constant may
also become unsigned. `1 << 31` overflows `int` (UB); `1u << 31` doesn't. Write register masks
with a `u` suffix.

## 4. Pitfalls and UB

| Code | What happens | Caught by |
|---|---|---|
| `uint16_t a, b; a * b` with large values | promoted to `int`, signed overflow (UB) | UBSan `signed-integer-overflow` |
| `if (~u8mask == u8value)` | `~` produced a negative `int` | GCC `-Wsign-compare` |
| `if (len - HDR > MAX)` with `uint16_t len` | `len - HDR` is a negative `int` that passes the check | nothing: exercise 05 compiles cleanly |
| `for (size_t i = n - 1; i >= 0; i--)` | never ends | `-Wtype-limits` (in `-Wextra`) |
| `now >= start + timeout` on a wrapping tick | wrong at the wrap | nothing: compare durations (exercise 06) |
| `count * size` for an allocation | wraps to a small size, then overflows the buffer | nothing: check first (exercise 04) |
| `(int16_t)some_float` out of range or NaN | UB (x86 gives `INT_MIN`, ARM saturates) | UBSan `float-cast-overflow` |
| `1 << 31`, `1 << 32` | UB (overflow, shift past width) | UBSan `shift` |
| plain `char` for bytes | sign extension on x86 only | review; use `uint8_t` |
| `abs(INT_MIN)`, `INT_MIN / -1` | UB | UBSan |

## 5. MISRA / CERT lens

- **MISRA C:2012, the essential type model (Rules 10.x).** MISRA classifies every expression
  by an "essential type" (boolean, character, signed, unsigned, enum, floating) and forbids
  implicit conversions to a narrower type or across categories, such as signed to unsigned.
  It also forbids mixing categories in arithmetic. The intent is to make every promotion and
  conversion in this lesson visible in the source. Directive 4.6 asks for fixed-width types
  instead of the basic integer types.
- MISRA also restricts the use of plain `char` to character data, and asks that unsigned
  constants carry a `u` suffix.
- **CERT C, INT rules.** Ensure unsigned operations don't wrap when wrapping isn't intended.
  Ensure signed operations don't overflow. Don't convert to a type that can't hold the value.
  Don't shift by a negative amount or by the width or more. **FLP rules:** range-check before
  converting floating-point values to integers.

## 6. Interview questions

1. What is integer promotion? What is the type of `a + b` for two `uint8_t`?
   <details><summary>Answer</summary>

   Before arithmetic, any integer type of lower rank than `int` (char, short, bit-fields) is
   converted to `int` if `int` can hold all its values, otherwise to `unsigned int`. So
   `uint8_t + uint8_t` is an `int`, and `200 + 100` is 300 with no wrap until it's stored
   into a `uint8_t`.
   </details>
2. What does `unsigned a = 6; int b = -20; a + b > 6` evaluate to, and why?
   <details><summary>Answer</summary>

   True. Same rank, so `b` converts to unsigned (4294967276), and the sum wraps to 4294967282,
   which is greater than 6. The compiler warns with `-Wsign-compare`.
   </details>
3. Why can multiplying two `uint16_t` values be undefined behaviour?
   <details><summary>Answer</summary>

   Both promote to signed `int`. 65535 × 65535 doesn't fit in a 32-bit `int`, so it's a signed
   overflow. Cast one operand to `uint32_t` first.
   </details>
4. Is `char` signed or unsigned?
   <details><summary>Answer</summary>

   Implementation-defined: signed on x86 ABIs, unsigned on ARM AAPCS. `char`, `signed char` and
   `unsigned char` are three distinct types. Use `int8_t`/`uint8_t` for numbers.
   </details>
5. How do you implement a timeout with a wrapping 32-bit tick counter?
   <details><summary>Answer</summary>

   Store the start tick and test `(uint32_t)(now - start) >= timeout`. Unsigned subtraction
   gives the correct elapsed time across the wrap, as long as the real elapsed time is under
   2^32 ticks. Never compare `now` with `start + timeout`.
   </details>
6. How do you detect overflow in `a + b` for `int32_t` without wider types?
   <details><summary>Answer</summary>

   Check before adding: `(b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)`.
   In GCC and Clang, `__builtin_add_overflow` does the same with a flag check. In C23,
   `ckd_add` from `<stdckdint.h>`.
   </details>
7. What happens when you convert `3.9e9f` to `int32_t`? To `uint32_t`?
   <details><summary>Answer</summary>

   `int32_t`: undefined (out of range). `uint32_t`: 3900000000, which fits. Negative floats
   converted to unsigned types are undefined too (`(unsigned)-1.0f`). Range-check in floating
   point first.
   </details>
8. Why is `(lo + hi) / 2` a bug in binary search?
   <details><summary>Answer</summary>

   `lo + hi` can overflow when both are large (signed: UB; unsigned: wraps to a small value).
   Use `lo + (hi - lo) / 2`.
   </details>
9. What is the type of `sizeof x`, and what goes wrong with `int n = -1; if (n < sizeof buf)`?
   <details><summary>Answer</summary>

   `size_t`, which is unsigned. `n` converts to `size_t`, so -1 becomes `SIZE_MAX`, and the
   check is false. Validate signed values with `n >= 0` before comparing them with sizes.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Integer promotion](exercises/01_warmup_predict_promotions/README.md) |
| 02 | warm-up | predict the output | [The type of an expression](exercises/02_warmup_predict_expression_types/README.md) |
| 03 | core | implement | [Saturating addition without overflow](exercises/03_core_saturating_add/README.md) |
| 04 | core | implement | [Compute a buffer size without overflow](exercises/04_core_checked_buffer_size/README.md) |
| 05 | core | find the bug | [The frame-length check that lets everything through](exercises/05_core_find_bug_frame_length/README.md) |
| 06 | core | find the bug | [The timeout that fails after 49.7 days](exercises/06_core_find_bug_tick_wraparound/README.md) |
| 07 | core | implement | [Convert a float to an integer safely](exercises/07_core_float_to_int_safely/README.md) |
| 08 | interview | implement | [Average two integers without overflow](exercises/08_interview_average_without_overflow/README.md) |
| 09 | interview | predict the output | [Signed meets unsigned](exercises/09_interview_predict_signed_unsigned/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R types_and_conversions --output-on-failure
```

## 8. Further reading

- ISO/IEC 9899:2018 (C17), final draft N2176: 6.3.1.1 (Boolean, characters and integers:
  integer promotions), 6.3.1.3 (signed and unsigned integers), 6.3.1.4 (real floating and
  integer), 6.3.1.8 (usual arithmetic conversions), 6.4.4.1 (integer constants).
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch Press, 2024): the chapter on arithmetic
  types.
- Jens Gustedt, *Modern C*, 3rd ed. (Manning): the sections on arithmetic types and
  conversions.
- SEI CERT C Coding Standard (free online): the INT and FLP rule sets.
- Joshua Bloch, "Extra, Extra - Read All About It: Nearly All Binary Searches and Mergesorts
  are Broken" (Google Research blog, 2006), on the midpoint overflow.
