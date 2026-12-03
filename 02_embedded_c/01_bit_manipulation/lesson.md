# Bit manipulation

## 1. Why it matters

Every peripheral is configured by setting and clearing bits in registers. Every compact
protocol packs fields into bits. Schedulers, allocators and filters use bit tricks for O(1)
decisions: highest-priority ready task, buddy-block size, power-of-two ring indices.
Interviewers use bit questions because they show instantly whether someone thinks in binary
and knows where C's integer rules bite.

## 2. Mental model

A `uint32_t` is 32 independent switches. Operators act on all of them in parallel:

```
          bit: 31                             7 6 5 4 3 2 1 0
 reg         = 0 ...                          0 0 1 0 1 1 0 0   (0x2C)
 mask BIT(3) = 0 ...                          0 0 0 0 1 0 0 0
 reg |  mask = 0 ...                          0 0 1 0 1 1 0 0   set    (already 1)
 reg & ~mask = 0 ...                          0 0 1 0 0 1 0 0   clear
 reg ^  mask = 0 ...                          0 0 1 0 0 1 0 0   toggle
 reg &  mask = 0 ...                          0 0 0 0 1 0 0 0   test (non-zero = set)

 a field: offset 4, width 3            ... 0 [1 1 0] 1 1 0 0
 mask = ((1u << 3) - 1u) << 4          ... 0 [1 1 1] 0 0 0 0   = 0x70
 read  = (reg & mask) >> 4             = 0b110
 write = (reg & ~mask) | ((v << 4) & mask)
```

Two C rules sit underneath everything:

1. **Integer promotion.** Operands narrower than `int` (`uint8_t`, `uint16_t`, `char`) are
   converted to `int` before any operator runs. `~(uint8_t)0x0F` is the `int` `-16`
   (0xFFFFFFF0), not `0xF0`.
2. **Shifts.** Shifting by a negative count or by ≥ the width of the promoted type is UB.
   Left-shifting a signed value into or past the sign bit is UB in C (C++20 made it defined).
   So `1 << 31` is UB with a 32-bit `int`, and `(1u << 32) - 1` is UB. Use unsigned operands
   (`1u`, `UINT32_C(1)`) and guard counts.

Tricks such as `x & (x - 1)` rely on modular arithmetic, which C guarantees **only for
unsigned types**. Do bit manipulation on unsigned types, always.

## 3. Core concepts

### 3.1 Set, clear, toggle, test, fields
From [examples/bit_ops_basics.c](examples/bit_ops_basics.c):

```c
#define BIT(n) (1u << (n))
reg |= BIT(5);  reg &= ~BIT(5);  reg ^= BIT(5);  if (reg & BIT(5)) { ... }

static inline uint32_t field_mask(unsigned offset, unsigned width) {
    return (0xFFFFFFFFu >> (32u - width)) << offset;   /* valid for width 1..32 */
}
```

Prefer `static inline` functions to macros where the arguments are expressions: they evaluate
each argument once and are type-checked. Macros are still needed for constants used in `case`
labels and static initialisers.

### 3.2 The lowest-set-bit family
From [examples/bit_tricks.c](examples/bit_tricks.c):

| Expression | Effect on `0101 1000` | Use |
|---|---|---|
| `x & (x - 1)` | `0101 0000` clear lowest set bit | popcount loop, power-of-two test |
| `x & (0u - x)` | `0000 1000` isolate lowest set bit | iterate set bits, Fenwick trees |
| `x \| (x - 1)` | `0101 1111` fill trailing zeros | |
| `x ^ (x - 1)` | `0000 1111` mask through lowest set bit | |
| `x && !(x & (x - 1))` | power of two? | ring-buffer sizes, alignment checks |

### 3.3 Alignment arithmetic
For a power-of-two `A`:

```
align_down(x) = x & ~(A - 1)          x = 100, A = 32:   0110 0100 & ~0001 1111 = 0110 0000 = 96
align_up(x)   = (x + A - 1) & ~(A - 1)                                      -> 128
offset        = x & (A - 1)                                                 -> 4
```

`align_up` can overflow near the top of the address space. Allocators must check.

### 3.4 Counting and finding bits
- Popcount: Kernighan's loop (one iteration per set bit), SWAR (parallel adds in a
  register), or `__builtin_popcount` (a `POPCNT`/`VCNT` instruction where available).
- Highest set bit: binary search on the position, or `31 - __builtin_clz(x)`, which is the
  `CLZ` instruction on ARMv7-M. FreeRTOS's optimised task selection uses exactly this on a
  ready-priority bitmap.
- `__builtin_ctz(0)` and `__builtin_clz(0)` are **undefined**. Guard zero.

### 3.5 Signed fields and sign extension
Sensors often deliver 12- or 24-bit two's-complement values. The portable conversion is to
flip the field's sign bit, then subtract it in signed arithmetic:
`(int32_t)(field ^ m) - (int32_t)m` with `m = 1u << (bits - 1)`. The shift-left-then-arithmetic-
shift-right trick relies on implementation-defined behaviour. GCC and Clang document it, but
MISRA flags it.

### 3.6 Bit-fields are not for registers
`struct { uint32_t en : 1; uint32_t mode : 2; }` looks tidy, but the bit order, the storage unit
and the access width are implementation-defined, and a write may compile to a byte or word
read-modify-write that the peripheral doesn't support. Use masks and shifts for hardware, and
bit-fields only for internal packed data (if at all).

## 4. Pitfalls and UB

| Code | Problem | Detected by |
|---|---|---|
| `1 << 31` | signed shift into the sign bit: UB | UBSan `shift` |
| `(1u << width) - 1` with width 32 | shift count = width: UB | UBSan |
| `uint8_t m = ~flags;` | promotion: the result is a negative `int`, narrowed | `-Wconversion` |
| `x & -x` on signed `int` | `-INT_MIN` overflows | UBSan |
| XOR swap with `a == b` | zeroes the value | tests only |
| `__builtin_clz(0)` | undefined result | nothing (garbage) |
| `-7 >> 1` | implementation-defined (arithmetic on GCC/Clang) | nothing; MISRA flags it |
| bit-fields over registers | access width and order unspecified | review only |

## 5. MISRA / CERT lens

- **MISRA C:2012, essential type model (Rules 10.x).** Bitwise operators and shifts should only
  be applied to operands of *essentially unsigned* type. The right operand of a shift must be
  less than the width of the left operand's essential type. Implicit conversions that narrow,
  or that change signedness, are restricted. Together these remove most bit-twiddling UB and
  most surprises. Expect to write `u` suffixes and explicit casts everywhere.
- MISRA C restricts bit-field types to unsigned or signed `int` (or explicitly sized types where
  the implementation documents them), and discourages relying on their layout.
- **CERT C, INT rules.** Use unsigned types for bitwise operations, use valid shift counts, and
  don't rely on the result of a right shift of a negative value.

## 6. Interview questions

1. **[CORE]** Set, clear, toggle and test bit `n` of a register.
   <details><summary>Answer</summary>

   `r |= 1u << n; r &= ~(1u << n); r ^= 1u << n; (r >> n) & 1u` (or `(r & (1u << n)) != 0`).
   Use `1u`, because `1 << 31` is UB with a 32-bit signed `int`.
   </details>
2. **[CORE]** How do you check whether `x` is a power of two? Why does it work?
   <details><summary>Answer</summary>

   `x != 0 && (x & (x - 1)) == 0`. Subtracting 1 flips the lowest set bit and every bit below
   it, so the AND clears exactly the lowest set bit. If nothing remains, there was only one.
   </details>
3. **[CORE]** Align an address up to a 64-byte boundary.
   <details><summary>Answer</summary>

   `(addr + 63) & ~(uintptr_t)63`. Works for any power-of-two alignment. Check for overflow
   near `UINTPTR_MAX` in an allocator.
   </details>
4. **[CORE]** Count the set bits in a word. Give two methods and their costs.
   <details><summary>Answer</summary>

   Kernighan: `while (x) { x &= x - 1; n++; }`, which costs O(number of set bits). SWAR:
   constant time, about 12 ALU operations plus one multiply. Or `__builtin_popcount`, which is
   one instruction on cores that have one. A 256-entry byte table costs 256 bytes of flash
   and four lookups.
   </details>
5. **[CORE]** Isolate the lowest set bit. Find its index.
   <details><summary>Answer</summary>

   `x & (0u - x)` (unsigned negation). Index: `__builtin_ctz(x)` for `x != 0`, or a binary
   search on the bit position, or a de Bruijn multiply plus a 32-entry table.
   </details>
6. **[CORE]** Swap two variables without a temporary. Should you?
   <details><summary>Answer</summary>

   `a ^= b; b ^= a; a ^= b;`. It fails if `a` and `b` are the same object (the value becomes
   0). It's also slower on modern CPUs, because each step depends on the previous one, while a
   temporary costs nothing after register renaming. Use a temporary.
   </details>
7. Reverse the bits of a 32-bit word in O(log n) steps.
   <details><summary>Answer</summary>

   Swap adjacent bits, then pairs, nibbles, bytes and halves with masks `0x55555555`,
   `0x33333333`, `0x0F0F0F0F`, `0x00FF00FF`: five steps. Cortex-M3+ has `RBIT`.
   </details>
8. Why shouldn't you map a peripheral register with C bit-fields?
   <details><summary>Answer</summary>

   The bit order, the storage unit, and the width of the generated loads and stores are
   implementation-defined. The compiler may perform byte accesses or extra read-modify-writes
   the hardware doesn't tolerate (write-1-to-clear bits, registers that only accept 32-bit
   accesses).
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Set, clear, toggle, test](exercises/01_warmup_set_clear_toggle/exercise.c) |
| 02 | warm-up | implement | [Read and write a register field](exercises/02_warmup_field_read_write/exercise.c) |
| 03 | core | implement | [Align up, align down](exercises/03_core_align_up_down/exercise.c) |
| 04 | core | implement | [Popcount and parity](exercises/04_core_popcount_parity/exercise.c) |
| 05 | core | implement | [Lowest bit, highest bit, next power of two](exercises/05_core_lowest_highest_bit/exercise.c) |
| 06 | core | implement | [Reverse the bits of a word](exercises/06_core_reverse_bits/exercise.c) |
| 07 | core | find the bug | [Status flags above bit 30](exercises/07_core_find_bug_flag_macros/exercise.c) |
| 08 | interview | implement | [The bit-trick round](exercises/08_interview_bit_tricks_bundle/exercise.c) |
| 09 | interview | implement | [Bit fields across byte boundaries](exercises/09_interview_bitstream_reader/exercise.c) |

## 8. Further reading

- Henry S. Warren Jr., *Hacker's Delight*, 2nd ed. (Addison-Wesley): Chapter 2 "Basics"
  (rightmost-bit manipulations), Chapter 3 "Power-of-2 Boundaries", Chapter 5 "Counting Bits",
  Chapter 7 "Rearranging Bits and Bytes".
- Sean Eron Anderson, "Bit Twiddling Hacks" (Stanford, free online).
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the material on bitwise
  operators, and the C23 bit and byte utilities (`<stdbit.h>`).
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed.: the
  instruction set chapter (`CLZ`, `RBIT`, `UBFX`, `BFI`).
