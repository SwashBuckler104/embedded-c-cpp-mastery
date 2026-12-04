# Strict aliasing and type punning

## 1. Why it matters

Embedded code constantly reinterprets bytes: a float sent over CAN, a received frame parsed as
words, a DSP buffer viewed as packed pixels. Do it with a pointer cast and the optimiser is
allowed to assume the two views never refer to the same memory. It then reorders or deletes
loads, and the bug appears only at `-O2`, only with a new compiler version, and no sanitizer
reports it. Knowing the rule, and the two or three correct idioms, is expected of any senior
embedded engineer.

## 2. Mental model

Every object has an **effective type** (normally its declared type). C17 6.5p7 says an object
may be accessed only through an lvalue whose type is:

```
  the effective type itself (or a const/volatile-qualified version)
  the signed/unsigned counterpart              int <-> unsigned int
  an aggregate/union containing such a member   struct pt { int x; } -> int
  a character type                              char, signed char, unsigned char
```

Anything else is undefined. The optimiser turns the rule into a **no-alias assumption**:

```
 int f(int *i, float *f) {          compiler's reasoning (type-based alias analysis):
     *i = 1;                          "an int* and a float* can't point to the same object,
     *f = 0.0f;                        so the store to *f can't change *i,
     return *i;                        so return 1 without reloading."
 }                                  -> mov eax, 1     (even if f really aliases i)
```

[01_c_foundations/10_undefined_behaviour/examples/demo_ub_strict_aliasing.c](../../01_c_foundations/10_undefined_behaviour/examples/demo_ub_strict_aliasing.c)
shows that function returning 1 while memory holds 0. With `-fno-strict-aliasing`,
[examples/demo_ub_no_strict_aliasing_flag.c](examples/demo_ub_no_strict_aliasing_flag.c)
returns 0.

Note the **one-way door**. A `char *` may read or write *any* object. But an object *declared*
as `uint8_t buf[64]` has effective type `unsigned char`, so reading it through a `uint32_t *` is
still a violation. Receive buffers are exactly this case.

## 3. Core concepts

### 3.1 The correct idioms

| Need | C | C++ |
|---|---|---|
| float ↔ integer bits | `memcpy(&u, &f, 4)` | `std::bit_cast<uint32_t>(f)` (C++20), else `std::memcpy` |
| look at bytes | `const unsigned char *p = (const unsigned char *)&obj;` | same, or `std::as_bytes(std::span{...})` |
| decode a field from a byte buffer | shifts on bytes (`02/02 endianness`), or `memcpy` | same |
| reinterpret within a union | **defined** (reads the bytes) | **undefined**: only the active member may be read |
| word-wise access to char buffers (libc internals) | `__attribute__((may_alias))` typedef | same (GCC/Clang extension) |

`memcpy` of a constant small size isn't a function call. GCC and Clang compile
`memcpy(&u, &f, 4)` to a single register move. The safe version is also the fast one. From
[examples/aliasing_rules.c](examples/aliasing_rules.c),
[examples/union_punning.c](examples/union_punning.c) and
[examples/bit_cast.cpp](examples/bit_cast.cpp):

```c
uint32_t bits; memcpy(&bits, &f, sizeof bits);            /* C and C++17 */
```
```cpp
static_assert(std::bit_cast<std::uint32_t>(1.0f) == 0x3F800000u);  // C++20, constexpr
```

### 3.2 Unions: the C vs C++ split
C99 TC3 added a footnote: reading a different member reinterprets the object representation.
C11 and C17 keep it. C++ has no such rule: a union has one active member, and reading another
is UB. GCC documents that it supports union punning in C++ as an extension. Portable C++ uses
`memcpy` or `std::bit_cast`.

### 3.3 `restrict`: the opposite direction
Strict aliasing lets the compiler assume differently *typed* pointers don't alias. `restrict`
lets *you* promise that same-typed pointers don't alias either, which is what enables
vectorising `void scale(float *restrict out, const float *restrict in, size_t n)`.

### 3.4 `-fno-strict-aliasing`
It turns off type-based alias analysis. The Linux kernel and some embedded codebases build
with it. It costs some optimisation, and it doesn't make the code standard C. Prefer fixing the
accesses. Note that GCC enables `-fstrict-aliasing` at `-O2` and above, so that's where these
bugs first appear.

### 3.5 Hardware registers
`volatile uint32_t *reg = (volatile uint32_t *)0x40021000u;` creates a pointer from an integer.
There's no object of another type there, so no aliasing rule is broken. The conversion itself
is implementation-defined, and MISRA asks for a documented deviation.

## 4. Pitfalls and UB

| Code | Problem | Tool |
|---|---|---|
| `*(uint32_t *)&f` | aliasing violation; may read stale data at `-O2` | none in GCC 11/Clang 14 (Clang 20 adds TypeSanitizer) |
| `(uint16_t *)rx_buf` then `w[i]` | aliasing violation and possible misalignment | UBSan catches only the misalignment |
| Union punning in a `.cpp` file | UB in C++ | none |
| `reinterpret_cast<T&>` between unrelated types | UB | none |
| Relying on `-fno-strict-aliasing` silently | code breaks when someone drops the flag | review |
| `memcpy` with mismatched sizes | reads or writes past an object | ASan (when really called) |

## 5. MISRA / CERT lens

- **MISRA C:2012, pointer conversions (Rules 11.x).** Casting between pointers to different
  object types is restricted, because that's where aliasing and alignment violations start.
  Conversions to pointer-to-character for byte access are the accepted exception.
- MISRA C's union rule (advisory) discourages unions for reinterpretation, because the result
  depends on representation. Projects that pun deliberately record a deviation.
- **MISRA C++:2023** forbids `reinterpret_cast` except in narrow cases, and union punning is
  outside the language anyway.
- **CERT C, EXP rule on incompatible types.** Don't access a variable through a pointer of an
  incompatible type.
- **CERT C++, EXP rule.** Don't access an object through a glvalue of an unrelated type.

## 6. Interview questions

1. **[CORE]** What is the strict aliasing rule?
   <details><summary>Answer</summary>

   An object may only be accessed through an lvalue of its own type (qualified or not), its
   signed/unsigned variant, an aggregate or union containing it, or a character type. The
   compiler assumes pointers to other types don't alias, and optimises (reorders or caches
   loads) on that basis.
   </details>
2. **[CORE]** How do you get the bits of a `float` safely in C? In C++?
   <details><summary>Answer</summary>

   C: `memcpy(&u, &f, sizeof u)` or a union. C++: `std::bit_cast<std::uint32_t>(f)` in C++20,
   else `std::memcpy`. Union punning is UB in C++. Both compile to a register move.
   </details>
3. **[CORE]** Why is `char *` special?
   <details><summary>Answer</summary>

   Character types may access any object's representation (read or write), so byte-wise code
   like `memcpy`, hashing and serialisation is always defined. The reverse is not allowed:
   reading a `char` array object as `uint32_t`.
   </details>
4. **[CORE]** Is union type punning legal?
   <details><summary>Answer</summary>

   In C (C99 TC3 onward): yes, it reinterprets the bytes. In C++: no, reading an inactive member
   is UB (GCC permits it as an extension). Use `memcpy` or `std::bit_cast` in C++.
   </details>
5. What does `-fno-strict-aliasing` do, and who uses it?
   <details><summary>Answer</summary>

   It disables type-based alias analysis, so the compiler assumes any pointer may alias any
   other. The Linux kernel and some legacy embedded codebases use it. It trades performance for
   tolerance of type punning, and isn't standard.
   </details>
6. How do optimised `memcpy`/`strlen` implementations read words from char buffers legally?
   <details><summary>Answer</summary>

   With a `may_alias` typedef (GCC/Clang), assembly, or `memcpy` of a word into a local. The
   library is also often compiled separately, so the optimiser can't see across the call.
   </details>
7. Why does the classic "fast inverse square root" code have UB, and how do you fix it?
   <details><summary>Answer</summary>

   `i = *(long *)&y` reads a float object through a `long` lvalue (and assumes `long` is 32-bit).
   Fix: `memcpy` into a `uint32_t` and back.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Float bits without UB](exercises/01_warmup_float_bits/exercise.c) |
| 02 | warm-up | quiz | [Defined or undefined?](exercises/02_warmup_aliasing_quiz/exercise.c) |
| 03 | core | implement | [Inverse square root without UB](exercises/03_core_fast_inverse_sqrt/exercise.c) |
| 04 | core | find the bug | [The Internet checksum that casts its buffer](exercises/04_core_find_bug_internet_checksum/exercise.c) |
| 05 | core | implement | [Classify an IEEE-754 float with a union](exercises/05_core_classify_float_union/exercise.c) |
| 06 | interview | implement (C++) | [Implement bit_cast](exercises/06_interview_cpp_bit_cast/exercise.cpp) |

## 8. Further reading

- ISO/IEC 9899:2018 (C17), 6.5 "Expressions", paragraphs 6-7 (effective type) and the footnote
  on union member access in 6.5.2.3. Use the free final working draft N2176.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the material on objects,
  effective types and type punning.
- cppreference.com: "Object", section "Strict aliasing", and `std::bit_cast`.
- Shafik Yaghmour, "What is the Strict Aliasing Rule and Why do we care?" (2018, widely
  mirrored).
