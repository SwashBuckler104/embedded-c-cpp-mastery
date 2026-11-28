# Strings: NUL termination, literals, `snprintf` and parsing

## 1. Why it matters

Firmware handles text more than people expect: NMEA from a GNSS receiver, AT commands to a
modem, shell commands over UART, log lines, configuration files. C has no string type, only
a convention: a `char` array that ends at the first `'\0'`. Every string bug is a broken
convention: a missing terminator, a write into a literal, or a length that ignores the
terminator.

## 2. Mental model

```
 char name[8] = "GPS";              const char *label = "GPS";

 stack (writable, yours):            .rodata / flash (read-only, shared, static lifetime)
 +---+---+---+----+----+----+----+----+         +---+---+---+----+
 | G | P | S | \0 | \0 | \0 | \0 | \0 |         | G | P | S | \0 |
 +---+---+---+----+----+----+----+----+         +---+---+---+----+
 sizeof name == 8, strlen(name) == 3                ^
                                              label | (8-byte pointer on the stack)
                                              sizeof label == 8, strlen(label) == 3
```

- **A string is a pointer to the first char**, and its length is found by scanning for
  `'\0'`. `strlen` is O(n), so a loop like `for (i = 0; i < strlen(s); i++)` is O(n²).
- **Capacity and length are different things.** A buffer of `size` bytes holds at most
  `size - 1` characters.
- **A literal is a static array** that lives for the whole program, may share storage with
  identical literals, and must not be modified. In C its type is `char[N]` (not `const`), for
  compatibility with old code, so the compiler won't stop you from writing to it unless you
  add `-Wwrite-strings`. Always point at literals with `const char *`.

## 3. Core concepts

### 3.1 Arrays vs pointers, `sizeof` vs `strlen`
From [examples/literals_and_arrays.c](examples/literals_and_arrays.c):

```c
char name[] = "IMU";            /* 4 bytes, writable copy */
const char *label = "IMU";      /* pointer to a read-only literal */
const char packed[] = "ab\0cd"; /* sizeof 6, strlen 2: the first '\0' ends it */
const char tag[3] = "GGA";      /* legal C: exactly 3 bytes, NO terminator */
```

The last form is useful for fixed-width fields in binary formats, but such an array is not a
string. Print it with `"%.*s"` and copy it with `memcpy`. Passing it to `strlen` is undefined
behaviour: [examples/demo_ub_missing_terminator.c](examples/demo_ub_missing_terminator.c) shows
ASan reporting `stack-buffer-overflow` inside `strlen`. Modifying a literal is undefined too:
[examples/demo_ub_modify_literal.c](examples/demo_ub_modify_literal.c) gets SIGSEGV on Linux,
because `.rodata` is mapped read-only. On an MCU running from flash, the write is silently
ignored or bus-faults.

### 3.2 `snprintf` is the safe formatter, if you read its return value
`snprintf(buf, size, ...)` writes at most `size` bytes, always terminates when `size > 0`, and
returns the length the full output *would* have had ([examples/snprintf_patterns.c](examples/snprintf_patterns.c)):

```c
int n = snprintf(buf, sizeof buf, "speed=%d", rpm);
bool truncated = n < 0 || (size_t)n >= sizeof buf;
int need = snprintf(NULL, 0, fmt, ...);           /* measure first */
```

The trap is appending with `pos += snprintf(buf + pos, size - pos, ...)`. After a truncation
`pos > size`, `size - pos` wraps around to nearly 2^64, and the next call overflows the
buffer (exercise 04 reproduces it under ASan). Clamp `pos` after every call, or keep the state
in a small builder with a sticky "truncated" flag (exercise 03). GCC's `-Wformat-truncation`
(in `-Wall`) catches truncations it can prove at compile time. Use `<inttypes.h>` macros
(`PRIu32`, `PRId64`) for fixed-width types, because `%u` for a `uint32_t` is wrong on targets
where it's `unsigned long`.

### 3.3 Copying and comparing
`strcpy` and `strcat` don't know the destination size. `strncpy` isn't a safe replacement:
it doesn't terminate on truncation, and it zero-pads. The safe forms are
`snprintf(dst, size, "%s", src)` or `strlcpy` (POSIX 2024). Implementing these yourself, and
the `strncpy` trap, are covered in
[03 Memory: memcpy, memmove and strings](../../03_memory_deep_dive/04_memcpy_memmove/lesson.md).
Compare contents with `strcmp`/`strncmp`. `a == b` compares addresses.

### 3.4 `<ctype.h>` needs `unsigned char`
`isdigit`, `toupper` and the rest take an `int` that must be `EOF` or a value representable as
`unsigned char`. On x86, plain `char` is signed, so a byte such as 0xE9 is passed as -23, and
that's undefined behaviour. Always write `isdigit((unsigned char)c)`. For protocol parsing,
explicit ranges (`c >= '0' && c <= '9'`) are clearer and independent of the locale
([examples/ctype_pitfalls.c](examples/ctype_pitfalls.c)).

### 3.5 Parsing in place
Embedded parsers avoid copies. They walk the buffer once, write `'\0'` over separators, and
return pointers into the original buffer (exercises 05 and 08). Don't use `strtok`: it skips
empty fields (fatal for NMEA, where `,,` means "no data"), and it keeps hidden static state, so
it isn't reentrant across tasks. Validate integrity (checksums, exercise 06) before trusting
any field.

### 3.6 Numbers to text and back
`itoa` is non-standard. Build digits from the end of a small local buffer, handle the sign
separately, and use an unsigned magnitude so `INT32_MIN` works (exercise 07). For text to
number, use `strtol` with full error checking (`errno`, end pointer, range). The bounded,
overflow-checked version is
[10 Undefined behaviour, exercise 07](../10_undefined_behaviour/exercises/07_interview_parse_i32/README.md).

## 4. Pitfalls and UB

| Code | What happens | Caught by |
|---|---|---|
| `char *s = "abc"; s[0] = 'A';` | writes to `.rodata`: SIGSEGV on Linux, ignored or fault on MCU | `-Wwrite-strings` at compile time; ASan `SEGV ... WRITE` |
| `char id[4]; memcpy(id, "GPGGA", 4); strlen(id)` | no terminator: reads past the array | ASan `stack-buffer-overflow` |
| `char buf[N]; strcpy(buf, input)` | overflow when input is long | `_FORTIFY_SOURCE` sometimes; ASan |
| `pos += snprintf(buf + pos, size - pos, ...)` | `size - pos` wraps after truncation, then overflow | ASan `heap-buffer-overflow` in `vsnprintf` |
| `strncpy(dst, src, sizeof dst)` | unterminated on truncation | GCC `-Wstringop-truncation` (sometimes) |
| `toupper(c)` with a negative `char` | UB (table index out of range) | nothing on glibc; crashes on some libcs |
| `if (s == "OK")` | compares addresses | `-Waddress` (GCC) / `-Wstring-compare` (Clang) |
| `for (i = 0; i < strlen(s); i++)` | O(n²) | review, profiler |
| `printf(user_text)` | format string attack, reads random stack words | `-Wformat-security` |
| `strtok` in two tasks | interleaved hidden state | review |
| `sizeof(ptr)` as a buffer size | 8, not the buffer size | `-Wsizeof-pointer-memaccess` |

## 5. MISRA / CERT lens

- **MISRA C:2012** requires that a string literal is only assigned to a pointer to
  `const`-qualified char (Rule 7.4), so `char *s = "x"` is a violation. It restricts the
  `<string.h>` functions to calls that can't access beyond the bounds of their arguments
  (Rule 21.17, added in Amendment 1), and asks for `<ctype.h>` arguments to be representable
  as `unsigned char` (Rule 21.13). Rule 21.6 bans the standard I/O functions altogether. Many
  projects allow `snprintf` through a documented deviation.
- **CERT C, STR rules.** Don't attempt to modify string literals. Guarantee storage for
  strings has room for the data and the terminator. Cast characters to `unsigned char` before
  passing them to `<ctype.h>`. Don't pass a non-terminated character sequence to a library
  function that expects a string. **FIO rules:** exclude user input from format strings.

## 6. Interview questions

1. What is the difference between `char s[] = "abc";` and `char *s = "abc";`?
   <details><summary>Answer</summary>

   The first is a 4-byte writable array initialised with a copy of the literal: `sizeof s == 4`.
   The second is a pointer to the literal itself, which lives in read-only storage:
   `sizeof s == 8` on LP64. Writing `s[0]` through the pointer is undefined behaviour (a
   segfault on Linux). Declare it `const char *`.
   </details>
2. What does `snprintf` return, and how do you detect truncation?
   <details><summary>Answer</summary>

   The number of characters the full output would have had (excluding the terminator), or a
   negative value on an encoding error. It's truncated if `n < 0 || (size_t)n >= size`. That
   return value also lets you size a buffer with `snprintf(NULL, 0, ...)`.
   </details>
3. Why is `strncpy` not a safe `strcpy`?
   <details><summary>Answer</summary>

   If the source is at least as long as the bound, it doesn't write a terminator, and if it's
   shorter, it zero-pads the whole rest of the buffer. Use `snprintf(dst, n, "%s", src)` or
   `strlcpy`, or `memcpy` with explicit termination.
   </details>
4. Implement `itoa` / reverse a string in place. What are the corner cases?
   <details><summary>Answer</summary>

   `itoa`: zero, negative numbers, `INT32_MIN` (negate in unsigned), buffer too small, digits
   generated in reverse. Reverse: empty and single-character strings, and not forming `s - 1`
   for the empty string. (Exercises 02 and 07.)
   </details>
5. Why must you cast to `unsigned char` before calling `isdigit`?
   <details><summary>Answer</summary>

   The `<ctype.h>` functions accept only `EOF` or values representable as `unsigned char`. A
   plain `char` holding a byte above 0x7F is negative on signed-char platforms, and passing it
   is undefined behaviour (an out-of-range table index in many implementations).
   </details>
6. Why is `strtok` a poor choice in firmware?
   <details><summary>Answer</summary>

   It keeps static state between calls, so it isn't reentrant or thread-safe (two tasks
   interleave), and it treats consecutive separators as one, so empty fields disappear. Use a
   hand-written splitter or `strtok_r`/`strsep` where available, and keep empty fields when
   the format needs them.
   </details>
7. How do you validate an NMEA sentence?
   <details><summary>Answer</summary>

   It must start with `$`, then XOR every character between `$` and `*`, and compare the result
   with the two hex digits after `*`. Reject a missing or malformed checksum, and only then parse
   the fields, keeping empty fields as "no data".
   </details>
8. What's wrong with `printf(msg);` where `msg` comes from a received packet?
   <details><summary>Answer</summary>

   A format string vulnerability: any `%` sequences in `msg` make `printf` read (or with `%n`,
   write) arbitrary stack data. Use `printf("%s", msg)`. `-Wformat-security` flags it.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Strings, sizes and lengths](exercises/01_warmup_predict_string_sizes/README.md) |
| 02 | warm-up | implement | [Reverse a string in place](exercises/02_warmup_reverse_in_place/README.md) |
| 03 | core | implement | [A bounded string builder for log lines](exercises/03_core_string_builder/README.md) |
| 04 | core | find the bug | [The status line that overflows its buffer](exercises/04_core_find_bug_log_line_overflow/README.md) |
| 05 | core | implement | [Split a sentence into fields, in place](exercises/05_core_split_fields/README.md) |
| 06 | core | implement | [Validate an NMEA sentence checksum](exercises/06_core_nmea_checksum/README.md) |
| 07 | interview | implement | [Integer to string (itoa) without the library](exercises/07_interview_int_to_string/README.md) |
| 08 | interview | implement | [Parse a `key = value` configuration line in place](exercises/08_interview_parse_key_value/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _01_strings --output-on-failure
```

## 8. Further reading

- ISO/IEC 9899:2018 (C17), final draft N2176: 6.4.5 (string literals), 7.4 (character
  handling `<ctype.h>`), 7.21.6.5 (`snprintf`), 7.24 (string handling `<string.h>`).
- Brian W. Kernighan and Dennis M. Ritchie, *The C Programming Language*, 2nd ed.
  (Prentice Hall, 1988): section 5.5, "Character Pointers and Functions".
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch Press, 2024): the chapter on
  characters and strings.
- SEI CERT C Coding Standard (free online): the STR rule set, and FIO30-C on format strings.
- NMEA 0183 sentence structure: the "NMEA revealed" pages of the free GPSD documentation
  (gpsd.gitlab.io) describe the framing and checksum.
