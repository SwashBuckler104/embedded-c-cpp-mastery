# Alignment and padding

## 1. Why it matters

On a Cortex-M0, reading a `uint32_t` from an odd address raises a HardFault. On an M7, a DMA
buffer that shares a cache line with another variable gets that variable corrupted by cache
maintenance. In a 2,000-entry RAM log, careless member order wastes tens of kilobytes. And
"what is `sizeof` of this struct?" is asked in nearly every embedded interview.

## 2. Mental model

Memory buses move aligned chunks. A 4-byte value at an address that is a multiple of 4 takes
one bus access. A misaligned one straddles two words or two cache lines, so the hardware either
splits it into two accesses (x86, Cortex-M3/M4 for single `LDR`/`STR`), or refuses with a fault
(Cortex-M0/M0+, and on M3/M4 multi-word `LDM`/`LDRD`, plus many DSPs).

```
 address: 0x00  0x01  0x02  0x03 | 0x04  0x05  0x06  0x07
          [ word 0 (aligned)    ] | [ word 1 (aligned)   ]
                [ uint32_t at 0x01 straddles both words  ]  -> 2 accesses or a fault
```

So each type has an **alignment**: the address of every object of that type must be a multiple
of it. On common ABIs it equals the type's size for scalars (`uint16_t` 2, `uint32_t` 4,
`double` 8 on x86-64 and AAPCS). The compiler inserts **padding** so that every member, and
every element of an array of structs, is aligned:

```
 struct { uint8_t a; uint32_t b; uint8_t c; uint16_t d; }   sizeof 12, align 4
 offset: 0    1    2    3    4    5    6    7    8    9    10   11
         [a ][pad][pad][pad][b              ][c ][pad][d       ]

 reordered { uint32_t b; uint16_t d; uint8_t a; uint8_t c; }  sizeof 8
         [b              ][d       ][a ][c ]
```

The three rules: a member starts at a multiple of its alignment; the struct's alignment is its
largest member alignment; the struct's size is rounded up to that alignment (tail padding).
These rules belong to the **ABI**, not to C. They differ between x86-64, i386 and AAPCS.

## 3. Core concepts

### 3.1 Measuring: `sizeof`, `offsetof`, `_Alignof`
From [examples/padding_probe.c](examples/padding_probe.c). Lock layouts that must match
hardware or a wire format with `_Static_assert(offsetof(T, field) == N, "...")`. A change in a
header then fails the build instead of a flight test.

### 3.2 Ordering members
Sort by alignment, largest first, to minimise padding (exercise 02). Sometimes you deliberately
keep hot fields together instead, for cache locality.

### 3.3 Over-alignment with `_Alignas`
DMA engines, caches and SIMD loads often need 16/32/64-byte alignment:
```c
static _Alignas(32) uint8_t s_dma_buffer[256];
typedef struct { uint8_t state; _Alignas(32) uint8_t rx[64]; } spi_ctx_t;  /* struct align 32 */
```
Static objects get the alignment automatically. Heap objects need `aligned_alloc` (C11) or a
hand-written `aligned_malloc` (exercise 06). Make DMA buffer *sizes* a multiple of the cache
line too, so clean and invalidate never touch neighbours.

### 3.4 Unaligned data from the outside world
Wire buffers and file formats are byte streams with no alignment guarantee. Read them with
`memcpy` into a local (a single load where the CPU allows it), or byte-wise shifts with
explicit endianness (`02_embedded_c/02_endianness`). Never cast the buffer pointer:
[examples/demo_ub_misaligned_load.c](examples/demo_ub_misaligned_load.c) shows UBSan
reporting `load of misaligned address ... which requires 4 byte alignment`.

### 3.5 Packed structs
`__attribute__((packed))` removes padding, and the compiler then generates safe (often
byte-wise) accesses for direct member use
([examples/unaligned_access.c](examples/unaligned_access.c)). The cost is slower access, plus
the trap: `&rec.value` produces a plain `uint32_t *` that may be misaligned. GCC warns with
`-Waddress-of-packed-member`. Use packed structs for describing layouts, and decode into normal
structs for processing.

### 3.6 `offsetof` and `container_of`
Subtracting `offsetof(T, member)` from a member pointer recovers the enclosing object. That's
the foundation of intrusive lists in Linux, FreeRTOS and Zephyr (exercise 03).

## 4. Pitfalls and UB

| Mistake | Consequence | Caught by |
|---|---|---|
| `*(uint32_t *)(buf + 1)` | UB; HardFault on M0, LDRD fault on M3/M4 | UBSan `alignment` |
| Taking `&packed.member` | misaligned plain pointer | `-Waddress-of-packed-member` |
| `memcpy(&s, wire, sizeof s)` with a padded `s` | wire layout ≠ struct layout | `_Static_assert` on sizes and offsets |
| DMA buffer without `_Alignas`, or not a multiple of the cache line | engine rejects it; cache invalidate corrupts neighbours | tests, or nothing (field bug) |
| `malloc` for an over-aligned type | only `alignof(max_align_t)` (typically 16) guaranteed | UBSan `alignment` on access |
| Assuming the same layout on i386 and x86-64 | `double` alignment differs | `_Static_assert` |
| Bit-fields for wire formats | layout implementation-defined | review |

## 5. MISRA / CERT lens

- **MISRA C:2012, pointer conversions (Rules 11.x).** A conversion from a pointer to one object
  type to a pointer to a different object type is restricted, because the result may be
  misaligned. That's exactly the buffer-to-struct cast.
- MISRA C does not allow the use of non-standard language extensions without documentation.
  `packed` attributes and `#pragma pack` need a recorded deviation.
- **CERT C, EXP rule on alignment.** Don't convert pointers into more strictly aligned pointer
  types.
- **CERT C, MEM practice.** Allocate over-aligned objects with `aligned_alloc`.
- **CERT C, DCL practice.** Don't assume a struct layout. Use `offsetof` and static assertions.

## 6. Interview questions

1. **[CORE]** What is `sizeof(struct { char a; int b; char c; })` and why? How do you shrink it?
   <details><summary>Answer</summary>

   12 on common ABIs: `a` at 0, 3 bytes of padding, `b` at 4, `c` at 8, then 3 bytes of tail
   padding so arrays keep `b` aligned. Reorder as `int b; char a; char c;` to get 8.
   </details>
2. **[CORE]** Why does a misaligned access fault on some CPUs and not others?
   <details><summary>Answer</summary>

   Buses and load/store units work on aligned units. Some cores (x86, Cortex-M3/M4 for single
   loads and stores) split the access in hardware at a cost. Others (Cortex-M0, many DSPs, and
   multi-word instructions everywhere) don't implement it and raise a fault. In C it's UB
   regardless.
   </details>
3. **[CORE]** How do you read a `uint32_t` from an unaligned buffer?
   <details><summary>Answer</summary>

   `memcpy(&v, p, 4)` (native byte order), or assemble it from bytes with shifts (explicit byte
   order). Both are defined at any alignment, and compilers emit one load where it's legal.
   </details>
4. **[CORE]** What are packed structs, and what do they cost?
   <details><summary>Answer</summary>

   A compiler extension that removes padding. Direct member access becomes unaligned-safe but
   slower (byte loads on strict targets), and pointers to members can be misaligned. Use them
   to describe wire layouts, not as working data structures.
   </details>
5. Write `aligned_malloc`/`aligned_free`.
   <details><summary>Answer</summary>

   Over-allocate by `align - 1 + sizeof(void *)`, round the address up past the stored-pointer
   slot, store the raw pointer just before the aligned block, and in `aligned_free` read it back
   and `free` it.
   </details>
6. Why must a DMA buffer on a cached core be cache-line aligned *and* sized?
   <details><summary>Answer</summary>

   Cache clean and invalidate operate on whole lines. If a line contains both the buffer and
   another variable, invalidating it after a DMA receive discards the CPU's pending write to
   the other variable, and cleaning before a transmit writes back stale neighbour data.
   </details>
7. What is `container_of`, and why is it legal?
   <details><summary>Answer</summary>

   `(type *)((char *)ptr - offsetof(type, member))`. It recovers the enclosing object from a
   pointer to one of its members. Byte-pointer arithmetic within one object is defined, and the
   result points to the original object.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict | [Struct sizes](exercises/01_warmup_predict_struct_sizes/exercise.c) |
| 02 | warm-up | refactor | [Reorder a struct to remove padding](exercises/02_warmup_reorder_struct/exercise.c) |
| 03 | core | implement | [container_of](exercises/03_core_container_of/exercise.c) |
| 04 | core | find the bug | [The DMA engine that rejects our buffers](exercises/04_core_find_bug_dma_alignment/exercise.c) |
| 05 | core | implement | [Compute a struct's layout like the compiler](exercises/05_core_struct_layout_calculator/exercise.c) |
| 06 | interview | implement | [aligned_malloc / aligned_free](exercises/06_interview_aligned_malloc/exercise.c) |
| 07 | interview | predict | [Unions, flexible arrays, _Alignas](exercises/07_interview_predict_layout_hard/exercise.c) |

## 8. Further reading

- Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Section 3.9.3
  "Data Alignment".
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed.: the
  memory system chapter (unaligned transfers).
- Ulrich Drepper, *What Every Programmer Should Know About Memory* (free PDF): the sections on
  cache lines and data layout.
- System V Application Binary Interface, AMD64 supplement, and Arm's *Procedure Call Standard
  for the Arm Architecture* (AAPCS): the sections on fundamental type alignment and aggregate
  layout (free online).
