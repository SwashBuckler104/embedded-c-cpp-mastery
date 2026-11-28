# Operators, precedence traps and sequencing

## 1. Why it matters

Driver code is dense with masks, shifts, increments and conditionals in single expressions:
`if (status & READY == 0)`, `len = hdr + payload + crc ? 2 : 0`, `v = *p++ << 8 | *p++`. Each
of those compiles, and each one is wrong. Precedence decides what an expression *means*, and
sequencing decides whether it means anything at all.

## 2. Mental model

The compiler turns an expression into a tree using precedence and associativity, then
evaluates the tree. The tree's shape is fixed by the grammar. The **order** in which sibling
subtrees run is mostly *not* fixed.

```
 status & READY == 0           what you meant           what C parses
                                    ==                        &
                                   /  \                      /  \
                                  &    0                status    ==
                                 / \                             /  \
                            status  READY                    READY   0
```

Precedence, tightest first (the ones that cause bugs are marked `<-`):

```
 postfix     a[i]  f()  .  ->  x++  x--
 unary       ++x --x  +  -  !  ~  *p  &x  (type)  sizeof          right to left
 multiply    *  /  %
 add         +  -
 shift       <<  >>                     <- looser than +:  1 << n + 1  is  1 << (n + 1)
 relational  <  <=  >  >=
 equality    ==  !=
 bitwise     &                          <- looser than ==: x & M == 0  is  x & (M == 0)
             ^
             |
 logical     &&                            (sequence point after the left operand)
             ||                            (sequence point after the left operand)
 conditional ?:                         <- looser than +:  a + b ? c : d  is  (a + b) ? c : d
 assignment  =  +=  -=  <<=  &=  ...       right to left
 comma       ,                             (sequence point)
```

**Sequencing.** A *side effect* is a change to an object (`=`, `++`, `+=`, a call that writes
memory). C11 says one evaluation is *sequenced before* another, or *unsequenced* with it:

```
 sequenced (left fully done first):   a && b   a || b   c ? x : y   a , b   end of full expression
                                       and before a function body starts running
 unsequenced (any order, even interleaved): operands of + - * / == & | < ..., function arguments

 UB rule: two unsequenced side effects on the same object, or a side effect and an unrelated
 read of that object, in either order:    i = i++ + 1;    a[i] = i++;    f(i++, i);
```

## 3. Core concepts

### 3.1 The three precedence traps
From [examples/precedence_traps.c](examples/precedence_traps.c). GCC and Clang catch the first
two under `-Wall`, and `-Werror` turns them into build errors. Neither catches the third when
the condition is a mask expression (exercise 04).

```c
if (status & STATUS_READY == 0)      /* status & 0: always false   -Wparentheses */
uint32_t w = hi << 8 + lo;           /* hi << (8 + lo)             -Wparentheses */
size_t n = 4 + payload + (flags & FLAG_CRC) ? 2 : 0;   /* 2 or 0       silent! */
```

Rule: parenthesise every mix of bitwise, shift and comparison operators, and put a `?:` that's
part of a bigger expression in its own named variable.

### 3.2 `*p++` and friends
Postfix binds tighter than unary, so `*p++` is `*(p++)`: it reads the object `p` points at,
then advances `p`. `(*p)++` increments the object. `++*p` increments the object and yields the
new value. `*d++ = *s++` is the canonical copy loop. It's well defined because `d` and `s` are
different objects, each modified once.

### 3.3 Comparisons and logical operators yield `int` 0 or 1
`(x > 0) - (x < 0)` is the sign of `x`. `count += (v >= lo) & (v <= hi)` counts without a
branch. `!!x` normalises any value to 0 or 1. `&&` and `||` short-circuit: the right operand
runs only when needed, which makes them perfect guards
([examples/evaluation_order.c](examples/evaluation_order.c)):

```c
if (s != NULL && s->ready)           /* s->ready only read when s is valid */
```

The flip side is that a side effect on the right may not happen. Exercise 05 is a validation
chain whose later checks, and their error counters, silently stop running after the first
failure.

### 3.4 Unspecified is not undefined
In `f() + g()` and `h(f(), g())`, either call may run first. The program is valid, but it
mustn't depend on the order. GCC often evaluates arguments right to left on x86-64, and Clang
left to right. Undefined is different: `i = i++ + 1` has no meaning at all, and the optimiser
may produce anything. The live demo is
[../10_undefined_behaviour/examples/demo_ub_unsequenced.c](../10_undefined_behaviour/examples/demo_ub_unsequenced.c).
No sanitizer detects unsequenced modifications. Only compiler warnings (`-Wsequence-point`,
`-Wunsequenced`) and review catch them.

### 3.5 Division and modulo
`/` truncates toward zero, and `a % b` takes the sign of `a`, so `-7 / 2 == -3` and
`-7 % 2 == -1`. `INT_MIN / -1` and `x / 0` are UB. Firmware usually wants ceiling division
(how many 64-byte DMA bursts), rounding to nearest (ADC scaling), or a non-negative modulo
(ring indices after a negative offset). Exercise 08 builds all of these without overflow.

### 3.6 Assignment and the comma operator
Assignment is an expression with a value, and it's right-associative: `a = b = 0`. `if (x = 0)`
assigns rather than compares. GCC and Clang warn unless it's wrapped in extra parentheses. The
comma operator evaluates left then right and yields the right value. Its legitimate uses are
`for (i = 0, j = n - 1; i < j; i++, j--)` and macros. The commas between function arguments
are separators, not comma operators, and give no ordering guarantee.

## 4. Pitfalls and UB

| Code | Problem | Caught by |
|---|---|---|
| `x & MASK == 0` | parsed as `x & (MASK == 0)` | `-Wparentheses` (GCC, Clang) |
| `a << n + 1` | shift by `n + 1` | `-Wparentheses` / `-Wshift-op-parentheses` |
| `a + b ? c : d` with a mask condition | the sum is the condition | nothing |
| `!flags & BIT` | `(!flags) & BIT` | `-Wparentheses` / `-Wlogical-not-parentheses` |
| `a < b < c` | `(a < b) < c`, compares 0/1 with `c` | GCC `-Wparentheses`; Clang 14 silent |
| `i = i++;`, `a[i] = i++;`, `f(i, i++)` | unsequenced: UB | `-Wsequence-point`, `-Wunsequenced` (partial); no sanitizer |
| `(*p++ << 8) \| *p++` | two unsequenced writes to `p`: UB | GCC `-Wsequence-point`; Clang misses it through `->` |
| `ok && do_work()` where `do_work` must always run | short-circuit skips it | nothing |
| depending on argument evaluation order | differs between compilers | nothing |
| `while (--n)` vs `while (n--)` | off by one | tests |
| `x / 0`, `INT_MIN / -1`, `INT_MIN % -1` | UB (and a trap on x86) | UBSan `integer-divide-by-zero`, `signed-integer-overflow` |

## 5. MISRA / CERT lens

- **MISRA C:2012, side effects and evaluation order (Rules 13.x).** These require that the
  value of an expression is the same under any permitted evaluation order, that the right
  operand of `&&` and `||` has no persistent side effects, that `++` and `--` aren't mixed
  with other side effects in one expression, and that the result of an assignment isn't used.
  The intent is to eliminate exercise 05 and every sequencing UB by construction.
- MISRA also advises against relying on C's precedence rules (Rule 12.1 asks for explicit
  parentheses) and restricts the comma operator (Rule 12.3).
- **CERT C, EXP rules.** Don't depend on the order of evaluation for side effects. Use
  parentheses for precedence. Don't make assumptions about the evaluation of `&&`/`||`
  operands' side effects. **INT rules:** ensure division and remainder can't divide by zero
  or overflow.

## 6. Interview questions

1. What does `if (reg & 0x80 == 0)` do?
   <details><summary>Answer</summary>

   `==` binds tighter than `&`, so it computes `reg & (0x80 == 0)`, which is `reg & 0`: the
   condition is always false. Write `(reg & 0x80) == 0`. GCC and Clang warn under `-Wall`.
   </details>
2. What is a sequence point? Name the places C guarantees ordering.
   <details><summary>Answer</summary>

   A point where all earlier side effects are complete and no later ones have started. C11
   rephrases this as a "sequenced before" relation. Ordering is guaranteed after the left
   operand of `&&`, `||`, `?:` and the comma operator, at the end of every full expression,
   and between evaluating a function's arguments and entering its body.
   </details>
3. Is `i = i++ + 1;` legal? `a[i] = i++;`? `x = i++ && i++;`?
   <details><summary>Answer</summary>

   The first two are undefined behaviour in C (unsequenced modification, or a modification
   plus an unrelated read). The third is well defined, because `&&` sequences its left operand
   before its right. Note that C++17 made some of these well defined (the right side of `=` is
   sequenced before the left), but C did not.
   </details>
4. Explain `*p++`, `(*p)++` and `++*p`.
   <details><summary>Answer</summary>

   `*p++` reads `*p`, then advances `p` (postfix binds tighter than `*`). `(*p)++` increments
   the pointee and yields its old value. `++*p` increments the pointee and yields the new
   value.
   </details>
5. What is the difference between unspecified and undefined behaviour? Give an example of each.
   <details><summary>Answer</summary>

   Unspecified: the standard allows several outcomes, and the program is still valid, for
   example the order of evaluating `f()` and `g()` in `f() + g()`. Undefined: there are no
   requirements at all, for example `i = i++`, signed overflow or out-of-bounds access.
   Implementation-defined is unspecified plus a documented choice, for example the
   signedness of `char`.
   </details>
6. What do `-7 / 2` and `-7 % 2` give in C? How do you get a non-negative index from a
   negative offset into a ring of size N?
   <details><summary>Answer</summary>

   -3 and -1 (truncation toward zero, remainder with the dividend's sign). For a ring index,
   compute `((i % n) + n) % n` when that can't overflow, or work in unsigned arithmetic. For
   power-of-two N, use `(unsigned)i & (N - 1)`.
   </details>
7. Why might `if (ptr && ptr->len > 0 && check(ptr))` be correct, while
   `ok = validate_a(x) && validate_b(x);` be a bug?
   <details><summary>Answer</summary>

   Short-circuiting is exactly what the guard wants: no dereference of NULL. But if
   `validate_b` has a side effect that must always happen (counting errors, logging, resetting
   hardware), it's skipped whenever `validate_a` fails. Call each in its own statement.
   </details>
8. What is wrong with `uint16_t v = (*p++ << 8) | *p++;`?
   <details><summary>Answer</summary>

   `p` is modified twice with no sequencing between the two operands of `|`: undefined
   behaviour. Even if the compiler did something sensible, the byte order would be
   unspecified. Read the bytes in separate statements.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Precedence and operators](exercises/01_warmup_predict_precedence/README.md) |
| 02 | warm-up | quiz | [Defined, unspecified or undefined?](exercises/02_warmup_defined_or_undefined_quiz/README.md) |
| 03 | core | implement | [Comparisons as values: sign, abs, clamp, count](exercises/03_core_comparisons_as_values/README.md) |
| 04 | core | find the bug | [The frame that is always two bytes long](exercises/04_core_find_bug_ternary_precedence/README.md) |
| 05 | core | find the bug | [The error counters that don't count](exercises/05_core_find_bug_short_circuit_counters/README.md) |
| 06 | core | implement | [A cursor-based binary parser](exercises/06_core_cursor_parser/README.md) |
| 07 | interview | predict the output | [Side effects and short-circuiting](exercises/07_interview_predict_side_effects/README.md) |
| 08 | interview | implement | [Integer division and modulo done right](exercises/08_interview_division_and_modulo/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R operators_and_sequencing --output-on-failure
```

## 8. Further reading

- ISO/IEC 9899:2018 (C17), final draft N2176: 5.1.2.3 (program execution: sequencing), 6.5
  (expressions, including the unsequenced side-effect rule in 6.5p2), Annex C (sequence
  points).
- Peter van der Linden, *Expert C Programming: Deep C Secrets* (Prentice Hall, 1994):
  chapter 2, on the precedence rules that are "wrong" and why.
- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch Press, 2024): the chapter on
  expressions and operators.
- SEI CERT C Coding Standard (free online): the EXP rule set.
- cppreference.com, "Order of evaluation" (C section), and "C Operator Precedence".
