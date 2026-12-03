# Pointers and arrays

## 1. Why it matters

Every buffer in firmware is an array: DMA targets, UART FIFOs, image tiles, CAN payloads. Every
driver passes them around as pointers. The relationship between arrays and pointers decides
whether `sizeof` returns the buffer length or 8, and whether `p + 1` moves one byte or one
struct. Most buffer overruns in shipped embedded code are a misunderstanding of exactly this.

## 2. Mental model

An array is a contiguous block of same-typed objects. A pointer is a variable that holds an
address *and* has a type that says what lives at that address.

```
uint16_t adc[4] = {100, 200, 300, 400};      uint16_t *p = adc;   /* == &adc[0] */

address:  0x1000  0x1002  0x1004  0x1006  0x1008
          +-------+-------+-------+-------+
   adc -> |  100  |  200  |  300  |  400  |     sizeof adc == 8   (the whole block)
          +-------+-------+-------+-------+
           ^       ^                       ^
           p       p + 1 (moves 2 bytes)   adc + 4: one past the end
                                           (may be formed and compared, never read)

   +--------+
p: | 0x1000 |   sizeof p == 8 on a 64-bit host, 4 on a Cortex-M: just an address
   +--------+
```

**Decay.** In almost every expression, the name of an array is converted to a pointer to its
first element. The array itself is not copied, and its length is lost. There are three
exceptions, and they are the source of every "sizeof is wrong" bug:

| Expression | What you get |
|---|---|
| `sizeof adc` | size of the whole array (8) |
| `&adc` | pointer to the whole array, type `uint16_t (*)[4]` |
| `char s[] = "abc";` | a string literal *copies into* a char array |

**Array parameters are pointers.** `void f(uint16_t buf[64])` declares
`void f(uint16_t *buf)`. The 64 is ignored by the compiler. A function can never learn the
length of an array it receives, so pass the length explicitly.

## 3. Core concepts

### 3.1 `sizeof` array vs pointer
From [examples/decay_and_sizeof.c](examples/decay_and_sizeof.c):

```c
uint16_t adc[16] = {0};
uint16_t *p = adc;
sizeof adc;          /* 32 */
sizeof p;            /* 8: just a pointer */
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))   /* only valid on real arrays */
```

GCC and Clang warn when you apply `sizeof` to an array parameter (`-Wsizeof-array-argument`)
or divide a pointer's size (`-Wsizeof-pointer-div`). With `-Werror` those become build errors.
Strict warnings are a teaching tool. The bug in exercise 06 slips past them because the
`sizeof` result goes through a variable first.

### 3.2 Pointer arithmetic scales by element size
`p + n` is the address `p + n * sizeof *p`. `q - p` (both into the same array) is the number
of *elements* between them, of type `ptrdiff_t`. `a[i]` is defined as `*(a + i)`. From
[examples/pointer_arithmetic.c](examples/pointer_arithmetic.c):

```c
imu_sample_t samples[8];                     /* 12-byte struct */
(uintptr_t)(samples + 3) - (uintptr_t)samples == 36
```

```
 uint8_t *b  : b, b+1, b+2 ...  step 1 byte
 uint32_t *w : w, w+1, w+2 ...  step 4 bytes
 imu_sample_t *s : s, s+1 ...   step 12 bytes
```

### 3.3 `&array` has a different type
`adc` decays to `uint16_t *`, but `&adc` is `uint16_t (*)[16]`. Both hold the same address.
`&adc + 1` jumps 32 bytes, past the whole array.

### 3.4 Half-open ranges and one past the end
C guarantees you can form the pointer `a + N` for an `N`-element array (but not read through
it), and compare it with any pointer into the array. That makes `[begin, end)` loops safe and
idiomatic:

```c
for (const int16_t *p = samples; p != end; p++) { sum += *p; }
```

Forming `a - 1` or `a + N + 1` is undefined, even if you never dereference it. Compilers do
use this: a loop that relies on such a pointer can be optimised in surprising ways.

### 3.5 Pointer comparison rules
- `==` and `!=` work between any two pointers of compatible type (and with `NULL`).
- `<`, `<=`, `>`, `>=` are only defined for pointers into the **same** array (or one past it).
  Comparing pointers into two different objects is undefined in C. That's why a portable
  `memmove` cannot simply test `dst < src` (see `03_memory_deep_dive/04_memcpy_memmove`).
  Casting both to `uintptr_t` and comparing gives an implementation-defined result that works
  on flat-memory MCUs.

### 3.6 Multidimensional arrays
`uint8_t img[3][4]` is three rows of four bytes, stored row by row. It decays to
`uint8_t (*)[4]`, a pointer to a row, **not** `uint8_t **`. See
[examples/multidim_arrays.c](examples/multidim_arrays.c).

```
img:  [r0c0 r0c1 r0c2 r0c3][r1c0 r1c1 r1c2 r1c3][r2c0 ...]
       ^ img (row 0)        ^ img + 1 (moves 4 bytes)
```

An array of pointers (`const uint8_t *table[2]`) is a different structure: each row lives
somewhere else and can have its own length. `argv` looks like this.

## 4. Pitfalls and UB

| Bug | What happens | Who catches it |
|---|---|---|
| `sizeof(param)` where `param` is an "array" parameter | gives the pointer size | GCC/Clang `-Wsizeof-array-argument` |
| `sizeof(ptr_member)` used as a length | copies 4 or 8 bytes regardless of the data | ASan at run time only (exercise 06) |
| Reading `a[N]` | out-of-bounds read | ASan: `stack-buffer-overflow` / `global-buffer-overflow` |
| Forming `a - 1` (e.g. `hi = a + n - 1` with `n == 0`) | UB even without a read | UBSan `pointer-overflow` sometimes, usually nothing |
| `p < q` across different objects | UB; works by accident on flat memory | nothing |
| Passing `int (*)[4]` where `int **` is expected | reads data as addresses | compiler error if types are kept honest |
| Casting `uint8_t *` to `uint32_t *` and dereferencing | misaligned access and aliasing violation | UBSan `alignment`, hardware fault on Cortex-M0 |

## 5. MISRA / CERT lens

- **MISRA C:2012, pointers and arrays (Rules 18.x).** These limit pointer arithmetic to
  pointers into arrays and require subtraction and relational comparison only between
  pointers to the same array. They also discourage deeply nested pointer types (more than two
  levels) and ban variable-length arrays. *Why:* every one of these is a common source of
  undefined behaviour that tools can't fully check.
- MISRA C also asks that array parameters, where used, are declared with a size that matches
  what the caller passes. It also restricts flexible array members.
- **CERT C, ARR rules.** Don't form or use out-of-bounds pointers or array subscripts. Don't
  apply `sizeof` to a pointer when you mean the array size. Guarantee that copies stay within
  the destination's bounds.
- In practice: pass `(ptr, len)` pairs, carry lengths in structs next to the pointers, and
  build with `-Werror` so the compiler-detectable cases never get through.

## 6. Interview questions

1. **[CORE]** What does `sizeof` return for an array declared in a function, and for the same
   array passed as a parameter? Why?
   <details><summary>Answer</summary>

   Inside the declaring scope it returns the size of the whole array (element size × count).
   As a parameter, the array has decayed: `T a[N]` in a parameter list means `T *a`, so
   `sizeof` gives the pointer size (8 on LP64, 4 on Cortex-M). The length must be passed
   separately.
   </details>
2. **[CORE]** `uint32_t *p;` What is `(char *)(p + 1) - (char *)p`?
   <details><summary>Answer</summary>

   4. Pointer arithmetic scales by `sizeof *p`. Casting to `char *` measures the distance in
   bytes.
   </details>
3. **[CORE]** What's the difference between `arr` and `&arr` for `int arr[10]`?
   <details><summary>Answer</summary>

   Same address, different types. `arr` decays to `int *` (step 4), and `&arr` is
   `int (*)[10]` (step 40). `&arr + 1` points past the whole array.
   </details>
4. **[CORE]** Is it legal to compute `a + n` for an `n`-element array? `a + n + 1`? `a - 1`?
   <details><summary>Answer</summary>

   `a + n` (one past the end) is legal to form and compare but not to dereference. The other
   two are undefined even if never dereferenced.
   </details>
5. Why can't you pass `int m[3][4]` to `void f(int **m)`?
   <details><summary>Answer</summary>

   `m` decays to `int (*)[4]`, a pointer to rows of 4 ints laid out contiguously. `int **`
   expects a pointer to an array of *pointers*. The function would interpret element data as
   addresses. Declare the parameter `int (*m)[4]` or `int m[][4]`, or pass a flat pointer
   plus a stride.
   </details>
6. Is `2[a]` valid C? Why?
   <details><summary>Answer</summary>

   Yes. `a[i]` is defined as `*(a + i)`, and addition commutes, so `2[a]` is `*(2 + a)`. It's
   a curiosity that shows subscripting *is* pointer arithmetic. Never write it in real code.
   </details>
7. **[CORE]** A struct used to hold `uint8_t payload[8]` and now holds `uint8_t *payload`.
   What breaks?
   <details><summary>Answer</summary>

   Any `sizeof(msg.payload)` silently changes meaning from "8 bytes of data" to "size of a
   pointer". On a 64-bit host both are 8, so the bug hides there. On a 32-bit MCU it copies
   4 bytes. Copies of the struct now share the buffer instead of copying it, and lifetime
   becomes the caller's problem.
   </details>
8. When is `p < q` undefined behaviour?
   <details><summary>Answer</summary>

   When `p` and `q` don't point into (or one past) the same array object. Use `==` for
   identity, and only order pointers within one buffer.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Reverse an array in place](exercises/01_warmup_reverse_array/exercise.c) |
| 02 | warm-up | predict | [Predict the output: sizeof](exercises/02_warmup_predict_sizeof/exercise.c) |
| 03 | core | implement | [Find the peak sample with half-open ranges](exercises/03_core_find_max/exercise.c) |
| 04 | core | implement | [Row and column sums with a pointer to an array](exercises/04_core_matrix_row_sums/exercise.c) |
| 05 | core | implement | [De-interleave a DMA scan buffer](exercises/05_core_deinterleave/exercise.c) |
| 06 | core | find the bug | [The payload copy that only works sometimes](exercises/06_core_find_bug_payload_copy/exercise.c) |
| 07 | interview | implement | [Binary search with pointers (lower bound)](exercises/07_interview_lower_bound/exercise.c) |
| 08 | interview | predict | [Pointer arithmetic and byte views](exercises/08_interview_predict_pointer_arithmetic/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Kernighan & Ritchie, *The C Programming Language*, 2nd ed., Chapter 5 "Pointers and Arrays".
- Peter van der Linden, *Expert C Programming: Deep C Secrets*: the chapters on arrays versus
  pointers and on multidimensional arrays.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the chapters on arrays and
  derived types.
- Jens Gustedt, *Modern C*, 3rd ed. (Manning): the sections on arrays and pointers (Level 1,
  "Derived data types").
- SEI CERT C Coding Standard, ARR rules (free online: wiki.sei.cmu.edu).
