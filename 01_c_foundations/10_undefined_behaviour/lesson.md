# Undefined behaviour

## 1. Why it matters

Undefined behaviour (UB) means the C standard places **no requirements** on what happens. The
program may work, crash, or quietly compute the wrong answer, and the result can change with
the compiler version, the optimisation level, or an unrelated edit. In a flight controller or
a motor driver that's the worst kind of bug. It passes every bench test at `-O0` and then
misbehaves in the release build.

## 2. Mental model

The optimiser is allowed to assume your program **never** executes UB. It uses that
assumption as a fact to simplify code.

```
 Source                                   What the optimiser reasons
 ----------------------------------       ---------------------------------------------------
 int will_wrap(int x) {                    "x + 1 overflowing is UB, so it never happens,
     return x + 1 < x;                      so x + 1 > x always, so return 0."
 }                                         -> compiles to: return 0;

 int f(int *p) {                           "*p was dereferenced, so p is not NULL (else UB),
     int v = *p;                            so the NULL check is dead code."
     if (p == NULL) return -1;             -> the check is deleted
     return v;
 }

 for (int i = 0; i < n; i += 4)            "i can't overflow, so the trip count is n/4"
                                           -> vectorised, assuming no wrap
```

So UB isn't "the hardware does something weird at that line". It's a broken contract, and its
effects can show up *before* the faulty line, or in code that looks unrelated.

Four categories in the standard (memorise them, interviewers ask):

| Category | Meaning | Example |
|---|---|---|
| Defined | exactly specified | unsigned wrap-around |
| Implementation-defined | the compiler chooses and documents it | `sizeof(long)`, `-7 >> 1`, signedness of `char` |
| Unspecified | one of several outcomes, undocumented, may vary | order of evaluating function arguments |
| **Undefined** | no requirements at all | signed overflow, out-of-bounds access, data race |

## 3. Core concepts

### 3.1 The catalogue, with what the tools say

Every row has a runnable `demo_ub_*` program in [examples/](examples/). Build each one with the
command at the top of its file (with `-fsanitize=address,undefined` where a sanitizer catches
it) and compare the report with the one quoted here.

| UB | Demo | Detected by | Report |
|---|---|---|---|
| Signed overflow | [demo_ub_signed_overflow.c](examples/demo_ub_signed_overflow.c) | UBSan | `runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'` |
| Out-of-bounds write | [demo_ub_out_of_bounds.c](examples/demo_ub_out_of_bounds.c) | ASan, or UBSan `object-size`/`bounds` | `stack-buffer-overflow ... WRITE of size 4` |
| Use after free | [demo_ub_use_after_free.c](examples/demo_ub_use_after_free.c) | ASan | `heap-use-after-free ... READ of size 4` plus alloc/free stacks |
| Shift ≥ width | [demo_ub_shift_too_far.c](examples/demo_ub_shift_too_far.c) | UBSan | `shift exponent 32 is too large for 32-bit type 'unsigned int'` |
| Null dereference | [demo_ub_null_deref.c](examples/demo_ub_null_deref.c) | UBSan / MMU | `load of null pointer of type 'int'` |
| Unsequenced modification | [demo_ub_unsequenced.c](examples/demo_ub_unsequenced.c) | compiler only | `-Wsequence-point` (GCC), `-Wunsequenced` (Clang) |
| Strict aliasing violation | [demo_ub_strict_aliasing.c](examples/demo_ub_strict_aliasing.c) | nothing in GCC 11/Clang 14 | wrong value at `-O2`: returns 1 while memory holds 0 |
| Uninitialised read | [demo_ub_uninitialised.c](examples/demo_ub_uninitialised.c) | MSan (Clang), Valgrind, sometimes `-Wmaybe-uninitialized` | garbage that changes between builds |

What each tool covers:

```
            compile-time         run-time
            ------------         ------------------------------------------------
 -Wall -Wextra ...  ASan (addresses)      UBSan (operations)       TSan (threads)
 sequence points    out-of-bounds         signed overflow          data races
 sizeof misuse      use-after-free/return shifts, alignment        lock-order inversion
 some uninit        double free, leaks    null deref, bounds       (module 04)
                    (heap, stack, global) float->int overflow
 nothing catches: strict aliasing (until recent Clang), most uninitialised reads
                  (MSan/Valgrind), intra-object overflow (only UBSan bounds)
```

### 3.2 How the optimiser exploits signed overflow

Unsigned arithmetic is modular, so `uint32_t` tick maths that wraps is correct and portable.
Signed arithmetic is not, so a range check written *after* the overflow is deleted:

```c
if (a + b < a) { /* overflow! */ }          /* WRONG: the compiler may remove this */
if (b > 0 && a > INT32_MAX - b) { ... }     /* RIGHT: test before the operation   */
if (__builtin_add_overflow(a, b, &r)) {...} /* RIGHT: GCC/Clang builtin            */
```

See [examples/checked_arithmetic.c](examples/checked_arithmetic.c) for pre-condition checks,
the builtins, and saturation (clamp instead of wrap), which DSP and control code usually want.

`-fwrapv` makes signed overflow wrap. It removes the UB but not the wrong answer, and it
pessimises loops. Treat it as a band-aid for legacy code, not a fix.

### 3.3 Integer promotion traps
Arithmetic on `uint8_t`/`uint16_t` operands happens in `int`. Two `uint16_t` values multiplied
can overflow a *signed* `int`: `uint16_t a = 65535; a * a` is UB on a 32-bit-int machine.
Cast one operand to `uint32_t` first. `~u8` is a negative `int`. More in
`01_types_and_integer_conversions`.

### 3.4 Sequence points (sequenced-before)
Between two sequence points, an object may be modified at most once, and if it's modified it
may be read only to compute its new value. `i = i++ + 1`, `a[i] = i++` and `f(i++, i++)` all
break this rule. The fix is always to split the statement.

### 3.5 Embedded-specific angles
- On a Cortex-M, address 0 is usually the vector table in flash, so `*NULL` *reads* fine and
  returns the initial stack pointer. A null dereference doesn't crash. Use the MPU to make
  page 0 inaccessible, or check pointers explicitly.
- On Cortex-M0/M0+, misaligned word access is a HardFault. On M3/M4/M7 it works for plain
  loads/stores but faults for `LDM`/`STM`/`LDRD`, and the compiler is allowed to use those
  instructions when it assumes alignment.
- Bare-metal targets rarely run sanitizers. Run the same C code on the host under
  ASan/UBSan/TSan in CI. That's the reason this course keeps hardware behind small interfaces.

## 4. Pitfalls and UB (exercise map)

| Trap | Exercise |
|---|---|
| Overflow check written after the operation | [01 checked add](exercises/01_warmup_checked_add/exercise.c) |
| `1 << 31`, `(1u << 32) - 1` | [02 safe shifts](exercises/02_warmup_safe_shifts/exercise.c) |
| `(a + b) / 2` overflows | [03 average](exercises/03_core_find_bug_average/exercise.c) |
| Off-by-one inside a struct (ASan blind spot) | [04 moving average](exercises/04_core_find_bug_moving_average/exercise.c) |
| Reading `n->next` after `free(n)` | [05 list free](exercises/05_core_find_bug_list_free/exercise.c) |

## 5. MISRA / CERT lens

- **MISRA C:2012, mandatory and required rules on UB.** MISRA's core purpose is to keep
  programs inside the defined subset of C. There are rules against reading uninitialised
  automatic objects, against unsequenced side effects, against shift counts out of range,
  against pointer arithmetic outside an array, and against using memory after its lifetime
  ends. Many are marked *undecidable*: no tool can check them perfectly, so code review and
  run-time testing (sanitizers on the host) are part of compliance.
- MISRA C also asks that unsigned integer wrap-around in constant expressions be avoided
  (wrap is defined, but usually unintended), and restricts mixing signed and unsigned operands
  (the "essential type" model).
- **CERT C, INT rules.** Ensure signed operations don't overflow. Ensure shifts use valid
  counts. Ensure conversions don't lose data.
- **CERT C, MEM and ARR rules.** Don't access freed memory. Don't form out-of-bounds pointers.
- **CERT C, EXP rules.** Don't depend on the order of evaluation for side effects. Don't read
  uninitialised memory.

## 6. Interview questions

1. **[CORE]** What is undefined behaviour, and why is it worse than a crash?
   <details><summary>Answer</summary>

   Behaviour the standard puts no requirements on. The compiler assumes it never happens and
   optimises on that basis, so the effects can appear elsewhere, change between builds, or
   look correct in testing. A crash is at least visible and repeatable.
   </details>
2. **[CORE]** Name six kinds of undefined behaviour and the tool that catches each.
   <details><summary>Answer</summary>

   Signed overflow (UBSan), out-of-bounds access (ASan, UBSan bounds), use-after-free and
   double free (ASan), shift by ≥ width (UBSan), null dereference (UBSan, or a segfault),
   misaligned access (UBSan alignment), data races (TSan), uninitialised reads (MSan,
   Valgrind), strict aliasing violations (largely no tool, so code review), unsequenced
   modification (compiler warnings).
   </details>
3. **[CORE]** Is unsigned overflow UB? Signed? Conversion of 300 to `int8_t`?
   <details><summary>Answer</summary>

   Unsigned arithmetic is defined and wraps modulo 2^N. Signed arithmetic overflow is UB.
   Converting an out-of-range value to a signed integer type is implementation-defined (or
   raises a signal), not UB. GCC documents modulo wrapping. C23 still leaves it
   implementation-defined.
   </details>
4. **[CORE]** Why might `if (x + 1 < x)` be removed by the compiler?
   <details><summary>Answer</summary>

   For signed `x` the overflow is UB, so the compiler may assume `x + 1 > x` always holds, and
   the condition becomes constant false. Check `x == INT_MAX` before adding, or use
   `__builtin_add_overflow`.
   </details>
5. **[CORE]** What is strict aliasing? Give a violation and the fix.
   <details><summary>Answer</summary>

   The compiler may assume pointers to incompatible types don't refer to the same object.
   Reading a `float`'s bits through `*(uint32_t *)&f` violates it. The fix is
   `memcpy(&u, &f, sizeof u)` (it compiles to a single move), a union in C, or `std::bit_cast`
   in C++20. Character types (`char`, `unsigned char`) may alias anything.
   </details>
6. What does UBSan miss that ASan catches, and the other way round?
   <details><summary>Answer</summary>

   ASan tracks memory addresses: overflows between objects, use-after-free, leaks. UBSan
   checks operations: overflow, shifts, alignment, and bounds on known array types. ASan
   can't see an overflow into the next member of the same struct. UBSan's bounds check can,
   when the array type is visible. Neither detects uninitialised reads or aliasing violations.
   </details>
7. On a Cortex-M3, what happens when you dereference NULL?
   <details><summary>Answer</summary>

   Usually nothing visible. Address 0 maps to flash (the vector table), so a read returns the
   initial MSP value and a write is ignored or bus-faults depending on the part. Enable an MPU
   region with no access at address 0 to trap it.
   </details>
8. Why is `i = i++ + 1;` undefined, but `i = i + 1;` fine?
   <details><summary>Answer</summary>

   The first modifies `i` twice (the `++` side effect and the assignment) without a sequence
   point between them, so the order isn't defined. The second modifies it once, and reads it
   only to compute the new value.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Overflow-checked add/sub](exercises/01_warmup_checked_add/exercise.c) |
| 02 | warm-up | implement | [Shifts without UB](exercises/02_warmup_safe_shifts/exercise.c) |
| 03 | core | find the bug | [Averaging two readings](exercises/03_core_find_bug_average/exercise.c) |
| 04 | core | find the bug | [The moving-average filter that eats its own index](exercises/04_core_find_bug_moving_average/exercise.c) |
| 05 | core | find the bug | [Freeing a linked list](exercises/05_core_find_bug_list_free/exercise.c) |
| 06 | interview | quiz | [Defined, implementation-defined, unspecified or undefined?](exercises/06_interview_ub_classification_quiz/exercise.c) |
| 07 | interview | implement | [A robust atoi](exercises/07_interview_parse_i32/exercise.c) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Robert C. Seacord, *Effective C*, 2nd ed. (No Starch, 2024): the chapters on integer types
  and representations, and on debugging, testing and analysis.
- Jens Gustedt, *Modern C*, 3rd ed. (Manning): the material on program failure and undefined
  behaviour.
- John Regehr, "A Guide to Undefined Behavior in C and C++" (blog series, Embedded in
  Academia), and Chris Lattner, "What Every C Programmer Should Know About Undefined
  Behavior" (LLVM project blog).
- The Clang documentation for AddressSanitizer, UndefinedBehaviorSanitizer and
  MemorySanitizer, which lists every check and its flag.
- SEI CERT C Coding Standard: INT, MEM, ARR and EXP rules (free online).
