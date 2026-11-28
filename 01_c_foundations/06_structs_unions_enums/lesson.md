# Structs, unions, enums and bit-fields

## 1. Why it matters

Structs are how firmware models everything: sensor samples, configuration blocks, message
frames, driver state. Unions model "one of several kinds of message". Enums name modes and
faults. Bit-fields pack flags. Each one has a rule that bites: struct copies are shallow, an
enum variable can hold values outside its list, and a bit-field's layout belongs to the
compiler, not to you.

## 2. Mental model

```
 struct: members one after another (plus padding)    union: all members at offset 0
 typedef struct { uint16_t id; float gain; } ch_t;    typedef union { uint32_t u; float f; uint8_t b[4]; } word_t;

 offset 0   2   4           8                        offset 0           4
        +---+---+-----------+                               +-----------+
        |id |pad|   gain    |   sizeof 8                    | u / f / b |   sizeof 4
        +---+---+-----------+                               +-----------+
                                                            one storage, several views

 tagged union: tag + union = "one of"                 flexible array member: header + payload
 +------+-----+-------------------------+              +----+-----+-----+----------------...
 | type | pad | imu / gps / battery     |              | id | len | crc | data[0] data[1] ...
 +------+-----+-------------------------+              +----+-----+-----+----------------...
  the tag says which member is valid                    one malloc: offsetof(packet_t, data) + len
```

- **Assignment copies bytes, not meaning.** `b = a` copies every member, including arrays
  inside the struct, but a pointer member is copied as an address. Both structs then share
  whatever it points at.
- **An enum is an integer.** The constants have type `int`. The enum type is some integer type
  the compiler picks (`unsigned int` or `int` on GCC/Clang, as small as 1 byte with
  `-fshort-enums`, which many ARM embedded toolchains use). A variable of enum type can hold
  values that aren't in the list.
- **A bit-field's layout is implementation-defined**: the bit order inside a unit, whether a
  field may straddle two units, and the unit size. Use bit-fields for compact flags in RAM, and
  masks and shifts for registers and wire formats.

Struct padding and alignment have their own topic:
[03 Memory: alignment and padding](../../03_memory_deep_dive/03_alignment_and_padding/lesson.md).

## 3. Core concepts

### 3.1 Initialising: designated initialisers and compound literals
From [examples/struct_basics.c](examples/struct_basics.c):

```c
channel_t ch = {.gain = 2.0f, .calib = {[2] = 7}};   /* everything unnamed is zero/NULL */
channel_t zero = {0};                                /* the portable "all zero" */
return (channel_t){.id = id, .gain = gain};          /* compound literal: a struct value */
```

Designated initialisers survive member reordering and document intent. For lookup tables
indexed by an enum, `[MODE_TORQUE] = 20000` keeps the table correct even if the enum is
renumbered.

### 3.2 Copying and comparing
Structs can be assigned, passed and returned by value. Small structs are returned in registers
(AAPCS returns up to 4 bytes in `r0`, and SysV x86-64 up to 16 bytes in `rax:rdx`), and larger
ones through a hidden pointer. Pass large structs by `const` pointer. Structs can't be compared
with `==`, and `memcmp` compares padding bytes, which may differ, so compare members. Exercise
04 is a "backup" taken by struct assignment that shares the table it was meant to protect.

### 3.3 Unions and tagged unions
A union's members share storage. Its size is that of the largest member, rounded up for
alignment. Pairing an enum tag with a union gives a variant type
([examples/tagged_union.c](examples/tagged_union.c)): message buses, command queues and parse
results all use it. Read only the member the tag names, and handle unknown tags (exercise 03).
C also allows reading a *different* member to reinterpret the bytes, which is type punning.
C++ doesn't. Details are in
[03 Memory: strict aliasing and type punning](../../03_memory_deep_dive/05_strict_aliasing_and_type_punning/lesson.md).
C11 anonymous structs and unions let you write `n.f` instead of `n.u.f`.

### 3.4 Enums
```c
typedef enum { LED_OFF, LED_SLOW_BLINK, LED_FAST_BLINK, LED_ON, LED_PATTERN_COUNT } led_pattern_t;
static const unsigned kPeriodMs[] = { [LED_OFF] = 0, [LED_SLOW_BLINK] = 1000, ... };
_Static_assert(sizeof kPeriodMs / sizeof kPeriodMs[0] == LED_PATTERN_COUNT, "table out of sync");
```

The `COUNT` sentinel sizes tables and bounds checks ([examples/enums_as_indices.c](examples/enums_as_indices.c)).
`switch` on an enum without a `default` lets `-Wswitch` (in `-Wall`) report any constant you
forgot. Keep a `default` or a check after the `switch` for corrupted values anyway. A cast from
wire data, `(mode_t)byte`, never validates. Range-check before indexing (exercise 06). Combine
flag enums as `unsigned`, because `A | B` is not one of the enum's values.

### 3.5 Bit-fields
```c
typedef struct { unsigned armed : 1; unsigned mode : 3; unsigned fault_code : 4; } status_bits_t;
```

That's 8 bits of flags in one `unsigned`, and convenient in RAM. But bit order, straddling,
unit size and the signedness of plain `int` fields are all implementation-defined, and you
can't take a field's address. Every write is a read-modify-write of the whole unit, which isn't
atomic with respect to ISRs. For registers, use masks and shifts
([examples/bitfields_and_flex_arrays.c](examples/bitfields_and_flex_arrays.c) shows the same
bits both ways). Vendor headers that do use bit-field register overlays rely on one specific
compiler's ABI.

### 3.6 Flexible array members
`uint8_t data[];` as the last member gives a variable-length payload in the same allocation as
the header: `malloc(offsetof(packet_t, data) + len)` (exercise 05). It adds nothing to
`sizeof`. Such structs can't be array elements or members of other structs, and assigning one
copies only the header.

### 3.7 Intrusive linked lists
`struct node { int32_t key; struct node *next; }` is the shape of RTOS ready lists, timer lists
and free lists. Walking a `node_t **` (a pointer to the link you might rewrite) removes the
special case for the head (exercise 08). Embedding the node inside the object and recovering
the object with `container_of` is in
[03 Memory: alignment and padding](../../03_memory_deep_dive/03_alignment_and_padding/lesson.md).

## 4. Pitfalls and UB

| Code | What happens | Caught by |
|---|---|---|
| `backup = active` where `active` holds a pointer | backup shares the pointee (shallow copy) | tests only |
| `table[(mode_t)wire_byte]` | out-of-bounds read for bytes >= COUNT | ASan `global-buffer-overflow`, UBSan `bounds` |
| `memcmp(&a, &b, sizeof a)` on structs | padding bytes make equal structs differ | review |
| `memcpy(buf, &msg, sizeof msg)` onto the wire | sends padding (an information leak), host byte order, union slack | review; serialise field by field |
| bit-field struct overlaid on a register | wrong bits on another compiler, RMW of the whole unit | nothing |
| reading a union member that doesn't match the tag | garbage values (or a trap representation) | tests; tag discipline |
| `switch (e)` with `default:` hiding a new enum constant | missing case silently handled as default | `-Wswitch-enum` (not in `-Wall`) |
| `enum e x = A \| B;` | not a listed value; C++ rejects it | `-Wassign-enum` (Clang) |
| `struct s *p = malloc(sizeof p)` | allocates a pointer's size | `-Wsizeof-pointer-memaccess` sometimes; ASan |
| flexible array struct assigned or put in an array | copies or lays out only the header | review (GCC 14 `-Wflex-array-member-not-at-end` covers nesting) |

## 5. MISRA / CERT lens

- **MISRA C:2012** restricts bit-fields to `unsigned int`, `signed int` or `_Bool` (Rule 6.1),
  and forbids single-bit signed bit-fields (Rule 6.2). It bans unions altogether (Rule 19.2,
  advisory), because reading another member gives implementation-defined results. Projects
  document a deviation for well-contained tagged unions. It forbids flexible array members
  (Rule 18.7). It requires `switch` statements to have a `default` clause (Rule 16.4), and
  enum constants to be unique, including implicit values (Rule 8.12). The intent throughout
  is that the program's meaning never depends on implementation-defined layout.
- **CERT C:** don't compare padding data (EXP42-C), allocate and copy structures containing a
  flexible array member dynamically (MEM33-C), and don't assume a struct's size is the sum of
  its members' sizes (EXP03-C).

## 6. Interview questions

1. What does struct assignment copy? What about a struct containing an array, or a pointer?
   <details><summary>Answer</summary>

   Every member, byte for byte (padding contents are unspecified). An array member is copied
   in full, which is the only way to "assign an array" in C. A pointer member is copied as an
   address, so both structs then share the pointee: a shallow copy. For a deep copy, copy the
   pointee explicitly.
   </details>
2. Why shouldn't you use bit-fields to map hardware registers?
   <details><summary>Answer</summary>

   Bit order within a unit, the unit size, straddling and padding are implementation-defined,
   so the layout can change between compilers or ABIs. Writes are a read-modify-write of the
   whole unit, which can't be guaranteed to happen in one access of the right width (bad for
   write-1-to-clear bits), and isn't atomic. Use `volatile` 32-bit registers with masks and
   shifts.
   </details>
3. What is a tagged union and when would you use one?
   <details><summary>Answer</summary>

   A struct holding an enum tag plus a union of alternatives, where the tag says which member is
   valid. It's a variant type without the heap: message frames, command queues, parse results.
   The size is the tag plus the largest member. Discipline: write the tag and the member
   together, switch on the tag, and reject unknown tags.
   </details>
4. What is `sizeof` an enum? Can an enum variable hold a value not listed in the enum?
   <details><summary>Answer</summary>

   The size is implementation-defined. The type is compatible with `char`, a signed or an
   unsigned integer type, chosen to hold all the constants. GCC/Clang use `int` or
   `unsigned int` by default, and much less with `-fshort-enums`. Yes, it can hold any value of
   that underlying type: casts don't validate. Range-check external data.
   </details>
5. What is a flexible array member? Why use it instead of a pointer?
   <details><summary>Answer</summary>

   An array with no size as a struct's last member. The header and payload come from one
   allocation, adjacent in memory: one malloc, one free, better locality, and it can be passed
   to I/O as one block. Size the allocation with `offsetof(T, data) + n`.
   </details>
6. Remove a node from a singly linked list without a special case for the head.
   <details><summary>Answer</summary>

   Walk `node_t **link = &head` while `*link` isn't the target, advancing with
   `link = &(*link)->next`. Then `*link = (*link)->next`. Because `link` points at whichever
   pointer refers to the node (the head pointer or a predecessor's `next`), one assignment
   handles every position.
   </details>
7. Why is `memcpy(tx_buf, &msg, sizeof msg)` a bad way to send a struct to another device?
   <details><summary>Answer</summary>

   It sends padding bytes (possibly leaking stale data), it uses host byte order, the layout
   depends on the compiler and ABI, and float formats can differ. Serialise field by field into
   a defined byte order. See
   [02 Embedded C: endianness and serialisation](../../02_embedded_c/02_endianness_and_serialisation/lesson.md).
   </details>
8. How do you keep an enum and its lookup table in sync?
   <details><summary>Answer</summary>

   Add a `COUNT` sentinel, size the table with it, use designated initialisers indexed by the
   constants, and add a `_Static_assert` that the table length equals `COUNT`. X-macros can
   generate both from one list (see [09 The preprocessor](../09_preprocessor/lesson.md)).
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Initialisation and copying](exercises/01_warmup_predict_init_and_copy/README.md) |
| 02 | warm-up | implement | [Enum to string with a checked lookup table](exercises/02_warmup_enum_names_table/README.md) |
| 03 | core | implement | [Dispatch tagged-union messages into robot state](exercises/03_core_tagged_union_messages/README.md) |
| 04 | core | find the bug | [The rollback that doesn't roll back](exercises/04_core_find_bug_shallow_copy/README.md) |
| 05 | core | implement | [Variable-length packets with a flexible array member](exercises/05_core_flexible_array_packet/README.md) |
| 06 | core | find the bug | [The mode byte from the wire](exercises/06_core_find_bug_enum_from_wire/README.md) |
| 07 | interview | quiz | [Structs, unions, enums and bit-fields](exercises/07_interview_struct_union_quiz/README.md) |
| 08 | interview | implement | [Linked list operations with a pointer to a pointer](exercises/08_interview_linked_list/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R structs_unions --output-on-failure
```

## 8. Further reading

- ISO/IEC 9899:2018 (C17), final draft N2176: 6.7.2.1 (structure and union specifiers,
  including bit-fields and flexible array members), 6.7.2.2 (enumeration specifiers), 6.7.9
  (initialisation, designated initialisers), 6.5.2.5 (compound literals), and the footnote
  in 6.5.2.3 on reading another union member.
- Brian W. Kernighan and Dennis M. Ritchie, *The C Programming Language*, 2nd ed.
  (Prentice Hall, 1988): chapter 6, "Structures" (6.8 unions, 6.9 bit-fields).
- Jens Gustedt, *Modern C*, 3rd ed. (Manning): the sections on structures and on
  enumerations.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch Press, 2024): the chapter on objects,
  functions and types (structures, unions, enumerations).
- SEI CERT C Coding Standard (free online): EXP42-C, MEM33-C, EXP03-C.
